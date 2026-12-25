import argparse
from getpass import getpass
import json
import socket
import sys


MODE = 'UDP'
PORT = 5101
HOST = '127.0.0.1'
DEFAULT_USER = 'zzz'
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


class Client:
    def __init__(self, port):
        self.transport = MODE
        self.sequence = 0
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.socket.settimeout(3)
        try:
            self.socket.connect((HOST, port))
        except OSError:
            self.socket.close()
            raise

    def request(self, action, **fields):
        if self.socket is None:
            raise ConnectionError("会话已关闭，请重新登录。")
        body = dict(fields, action=action)
        self.sequence += 1
        body["id"] = self.sequence
        self.socket.send(encode(body))
        reply = decode(self.socket.recv(WIRE_LIMIT + 1))
        if reply.get("id") != self.sequence:
            raise ConnectionError("应答与请求不匹配，请重新登录。")
        return self.check(reply)

    @staticmethod
    def check(reply):
        if reply.get("ok") is not True:
            raise Rejected(reply.get("error", "服务端拒绝请求。"))
        return reply

    def send_text(self, text):
        return self.request("text", text=validate_text(text, self.transport))["text"]

    def close(self):
        if self.socket is not None:
            self.socket.close()
            self.socket = None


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
                    raise Rejected("文件传输只支持 TCP。")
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
