import argparse
from getpass import getpass
import json
import socket
import sys
import hashlib
import os
from pathlib import Path
import stat


MODE = 'TCP'
PORT = 5102
HOST = '127.0.0.1'
DEFAULT_USER = 'zzz'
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


def read_frame(reader):
    line = reader.readline(WIRE_LIMIT + 2)
    if not line:
        raise ConnectionError("服务端已关闭连接。")
    if not line.endswith(b"\n") or len(line) > WIRE_LIMIT + 1:
        raise ConnectionError("TCP 消息边界无效。")
    return decode(line[:-1])


class Client:
    def __init__(self, port):
        self.transport = MODE
        self.socket = socket.create_connection((HOST, port), 5)
        self.reader = self.socket.makefile("rb")

    def request(self, action, **fields):
        if self.socket is None:
            raise ConnectionError("会话已关闭，请重新登录。")
        body = dict(fields, action=action)
        self.socket.sendall(encode(body) + b"\n")
        return self.receive_tcp()

    @staticmethod
    def check(reply):
        if reply.get("ok") is not True:
            raise Rejected(reply.get("error", "服务端拒绝请求。"))
        return reply

    def send_text(self, text):
        return self.request("text", text=validate_text(text, self.transport))["text"]

    def close(self):
        if self.reader is not None:
            self.reader.close()
            self.reader = None
        if self.socket is not None:
            self.socket.close()
            self.socket = None

    def receive_tcp(self):
        return self.check(read_frame(self.reader))

    def send_file(self, path):
        if self.transport != "TCP":
            raise FileRejected("文件传输只支持 TCP。")
        path = Path(path)
        if not path.is_file():
            raise FileRejected("请选择一个普通文件。")
        with path.open("rb") as source:
            info = os.fstat(source.fileno())
            if not stat.S_ISREG(info.st_mode):
                raise FileRejected("请选择一个普通文件。")
            size = info.st_size
            validate_file(path.name, size)
            if self.request("file", name=path.name, size=size).get("ready") is not True:
                self.close()
                raise TransferError("服务端未确认接收。")
            digest = hashlib.sha256()
            try:
                remaining = size
                while remaining:
                    data = source.read(min(remaining, CHUNK))
                    if not data:
                        raise TransferError("发送期间文件变短。")
                    self.socket.sendall(data)
                    digest.update(data)
                    remaining -= len(data)
                reply = self.receive_tcp()
                if (reply.get("size") != size or reply.get("sha256") != digest.hexdigest()
                        or not isinstance(reply.get("name"), str)):
                    raise TransferError("文件完整性校验失败。")
            except (OSError, Rejected):
                self.close()
                raise
            return reply["name"], size, reply["sha256"]


def main():
    parser = argparse.ArgumentParser(description=f"{MODE} 本机实验客户端")
    parser.add_argument("--port", type=int, default=PORT)
    args = parser.parse_args()
    if not 1 <= args.port <= 65535:
        parser.error("端口范围为 1–65535。")
    client = None
    logged_in = False
    try:
        client = Client(args.port)
        while not logged_in:
            user = input(f"用户名（回车使用 {DEFAULT_USER}）：").strip() or DEFAULT_USER
            if user.lower() in ("quit", "/quit"):
                return 0
            password = getpass("口令：") if sys.stdin.isatty() else input("口令：")
            try:
                client.request("login", user=user, password=password)
            except Rejected as exc:
                print(exc)
                continue
            logged_in = True
            print("登录成功")
        print("直接输入文本。退出输入 quit。" + ("发送文件：/send 文件路径。" if MODE == "TCP" else ""))
        while True:
            text = input("> ")
            if text.strip().lower() in ("quit", "/quit"):
                break
            try:
                if text == "/send" or text.startswith("/send "):
                    if MODE != "TCP":
                        raise Rejected("文件传输只支持 TCP。")
                    filename = text[len("/send"):].strip()
                    if not filename:
                        raise Rejected("请输入 /send 文件路径。")
                    if len(filename) >= 2 and filename[0] in ('"', "'") and filename[-1] == filename[0]:
                        filename = filename[1:-1]
                    name, count, _ = client.send_file(Path(filename).expanduser())
                    print(f"已保存：{name}（{count} 字节）")
                else:
                    print(f"回显：{client.send_text(text)}")
            except Rejected as exc:
                print(exc)
    except (KeyboardInterrupt, EOFError):
        print()
    except OSError as exc:
        print(f"连接或传输失败：{exc}。请检查服务端及端口。", file=sys.stderr)
        return 1
    finally:
        if client is not None:
            if logged_in:
                try:
                    client.request("logout")
                except (Rejected, OSError):
                    pass
            client.close()
    print("客户端已退出")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
