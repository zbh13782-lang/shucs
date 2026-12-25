import argparse
import hashlib
import hmac
import json
import socketserver
import sys
from threading import Lock, Thread
import os
from pathlib import Path
import socket
import tempfile


MODE = 'TCP'
PORT = 5102
HOST = '127.0.0.1'
WIRE_LIMIT = 16384
TEXT_LIMITS = {MODE: 4092}
FILE_LIMIT = 26214400
CHUNK = 65536


class Rejected(ValueError):
    pass


def encode(message):
    data = json.dumps(message, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    if len(data) > WIRE_LIMIT:
        raise Rejected("消息超过协议长度限制。")
    return data


def decode(data):
    if not data or len(data) > WIRE_LIMIT:
        raise Rejected("消息长度无效。")
    try:
        message = json.loads(data.decode("utf-8"))
    except (UnicodeError, ValueError, RecursionError) as exc:
        raise Rejected("消息格式无效。") from exc
    if not isinstance(message, dict):
        raise Rejected("消息格式无效。")
    return message


def validate_text(text, transport):
    limit = TEXT_LIMITS[transport]
    if not isinstance(text, str):
        raise Rejected("请输入文本。")
    try:
        size = len(text.encode("utf-8"))
    except UnicodeError as exc:
        raise Rejected("文本编码无效。") from exc
    if size > limit:
        raise Rejected(f"{transport} 文本最多 {limit} 字节。")
    return text


AUTH_USER = 'zzz'


def authenticated(message):
    password = message.get("password")
    expected = os.environ.get("LAB_PASSWORD", "")
    if not expected or message.get("user") != AUTH_USER or not isinstance(password, str):
        return False
    return hmac.compare_digest(password.encode("utf-8", "surrogatepass"), expected.encode())


def log_received_text(log, text):
    single_line = "".join(char if char.isprintable() else ascii(char)[1:-1] for char in text)
    log(f"已接收:{single_line}")


def dispatch(message, logged_in, transport):
    action = message.get("action")
    if action == "login":
        if not authenticated(message):
            return False, {"ok": False, "error": "用户名或口令错误。"}
        return True, {"ok": True}
    if action == "logout":
        return False, {"ok": True}
    if not logged_in:
        raise Rejected("请先登录。")
    if action == "text":
        return True, {"ok": True, "text": validate_text(message.get("text"), transport)}
    raise Rejected("未知请求。")


def read_frame(reader):
    line = reader.readline(WIRE_LIMIT + 2)
    if not line:
        raise ConnectionError("服务端已关闭连接。")
    if not line.endswith(b"\n") or len(line) > WIRE_LIMIT + 1:
        raise ConnectionError("TCP 消息边界无效。")
    return decode(line[:-1])


class FileRejected(Rejected):
    pass


class TransferError(ConnectionError):
    pass


def validate_file(name, size):
    if (not isinstance(name, str) or not name or name in (".", "..")
            or any(c in name for c in ("/", "\\", ":"))
            or any(ord(c) < 32 or 0xD800 <= ord(c) <= 0xDFFF for c in name)
            or len(name.encode("utf-8")) > 220 or Path(name).name != name):
        raise FileRejected("文件名无效或过长。")
    if type(size) is not int or not 0 <= size <= FILE_LIMIT:
        raise FileRejected("单个文件最多 25 MiB。")


def publish_file(temp, directory, name):
    original = Path(name)
    for n in range(10000):
        filename = name if n == 0 else f"{original.stem} ({n}){original.suffix}"
        try:
            os.link(temp, directory / filename)
        except FileExistsError:
            continue
        return filename
    raise OSError("同名文件过多。")


def receive_file(sock, reader, message, directory):
    name, size = message.get("name"), message.get("size")
    validate_file(name, size)
    directory.mkdir(parents=True, exist_ok=True)
    digest = hashlib.sha256()
    temporary = None
    try:
        try:
            handle = tempfile.NamedTemporaryFile(dir=directory, prefix=".transfer-", delete=False)
        except OSError as exc:
            raise Rejected("接收目录不可写。") from exc
        with handle:
            temporary = Path(handle.name)
            sock.settimeout(15)
            send_frame(sock, {"ok": True, "ready": True})
            remaining = size
            while remaining:
                data = reader.read(min(remaining, CHUNK))
                if not data:
                    raise TransferError("文件未接收完整。")
                handle.write(data)
                digest.update(data)
                remaining -= len(data)
        result = publish_file(temporary, directory, name)
        return {"ok": True, "name": result, "size": size, "sha256": digest.hexdigest()}
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
        sock.settimeout(None)


class TcpRequest(socketserver.BaseRequestHandler):
    def handle(self):
        owner = self.server.owner
        sock = self.request
        with owner.lock:
            if owner.closing:
                return
            owner.tcp_clients.add(sock)
        logged_in = False
        try:
            with sock.makefile("rb") as reader:
                while True:
                    message = read_frame(reader)
                    action = message.get("action")
                    try:
                        if action == "file" and logged_in:
                            reply = receive_file(sock, reader, message, owner.directory)
                            owner.log(f"已接收：{reply['name']}（{reply['size']} 字节）")
                        else:
                            logged_in, reply = dispatch(message, logged_in, "TCP")
                    except Rejected as exc:
                        reply = {"ok": False, "error": str(exc)}
                    if action == "login":
                        owner.log("TCP 登录成功" if reply["ok"] else "TCP 登录被拒绝")
                    if action == "text" and reply["ok"]:
                        log_received_text(owner.log, reply["text"])
                    send_frame(sock, reply)
        except OSError:
            pass
        except Rejected:
            pass
        finally:
            with owner.lock:
                owner.tcp_clients.discard(sock)


class TcpServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True


def send_frame(sock, message):
    sock.sendall(encode(message) + b"\n")


class LabServer:
    def __init__(self, transport, port, directory, log):
        self.transport = transport
        self.directory = Path(directory).expanduser().resolve()
        self.log = log
        self.lock = Lock()
        self.tcp_clients = set()
        self.closing = False
        service, handler = (TcpServer, TcpRequest)
        self.service = service((HOST, port), handler)
        self.service.owner = self
        self.port = self.service.server_address[1]
        self.thread = Thread(target=self.service.serve_forever, kwargs={"poll_interval": 0.05}, daemon=True)
        self.thread.start()
        self.log(f"READY {transport} {HOST}:{self.port}")

    def drop_clients(self):
        with self.lock:
            for client in self.tcp_clients:
                try:
                    client.shutdown(socket.SHUT_RDWR)
                except OSError:
                    pass
        self.log(f"{self.transport} 已结束当前会话")

    def close(self):
        with self.lock:
            if self.closing:
                return
            self.closing = True
        self.service.shutdown()
        self.drop_clients()
        self.service.server_close()
        self.thread.join()
        self.log(f"STOPPED {self.transport}")

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


def main():
    parser = argparse.ArgumentParser(description=f"{MODE} 本机实验服务端")
    parser.add_argument("--port", type=int, default=PORT)
    if MODE == "TCP":
        parser.add_argument("--save-dir", type=Path, default=Path(__file__).resolve().parent / "接收文件")
    args = parser.parse_args()
    if not 0 <= args.port <= 65535:
        parser.error("端口范围为 0–65535。")
    try:
        with LabServer(MODE, args.port, getattr(args, "save_dir", None), print) as server:
            print("控制命令：status（状态）、drop（结束会话）、stop（停止）", flush=True)
            for line in sys.stdin:
                action = line.strip().lower()
                if action == "stop":
                    break
                if action == "drop":
                    server.drop_clients()
                elif action == "status":
                    with server.lock:
                        count = len(server.tcp_clients)
                    print(f"STATUS {MODE} 端口={server.port} 会话或连接={count}", flush=True)
                elif action:
                    print("可用命令：status、drop、stop", flush=True)
    except KeyboardInterrupt:
        return 0
    except OSError as exc:
        print(f"服务端启动或运行失败：{exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
