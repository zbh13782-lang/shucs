import argparse
import hmac
import json
import socketserver
import sys
from threading import Lock, Thread
import os


MODE = 'UDP'
PORT = 5101
HOST = '127.0.0.1'
WIRE_LIMIT = 16384
TEXT_LIMITS = {MODE: 1000}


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
    if action == "file" and transport == "UDP":
        raise Rejected("文件传输只支持 TCP，请切换协议。")
    raise Rejected("未知请求。")


class UdpRequest(socketserver.BaseRequestHandler):
    def handle(self):
        wire, sock = self.request
        owner = self.server.owner
        token, action = None, None
        try:
            message = decode(wire)
            token = message.get("id")
            action = message.get("action")
            if not isinstance(token, int):
                return
            with owner.lock:
                logged_in, reply = dispatch(message, self.client_address in owner.udp_clients, "UDP")
                if logged_in:
                    owner.udp_clients.add(self.client_address)
                else:
                    owner.udp_clients.discard(self.client_address)
        except Rejected as exc:
            reply = {"ok": False, "error": str(exc)}
        if token is not None and action == "login":
            owner.log("UDP 登录成功" if reply["ok"] else "UDP 登录被拒绝")
        if token is not None and action == "text" and reply["ok"]:
            log_received_text(owner.log, reply["text"])
        if token is not None:
            sock.sendto(encode(dict(reply, id=token)), self.client_address)


class UdpServer(socketserver.UDPServer):
    max_packet_size = WIRE_LIMIT + 1


class LabServer:
    def __init__(self, transport, port, directory, log):
        self.transport = transport
        self.log = log
        self.lock = Lock()
        self.udp_clients = set()
        self.closing = False
        service, handler = (UdpServer, UdpRequest)
        self.service = service((HOST, port), handler)
        self.service.owner = self
        self.port = self.service.server_address[1]
        self.thread = Thread(target=self.service.serve_forever, kwargs={"poll_interval": 0.05}, daemon=True)
        self.thread.start()
        self.log(f"READY {transport} {HOST}:{self.port}")

    def drop_clients(self):
        with self.lock:
            self.udp_clients.clear()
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
                        count = len(server.udp_clients)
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
