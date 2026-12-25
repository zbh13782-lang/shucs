import hashlib
import os
import socket
import stat
from pathlib import Path

from .protocol import (CHUNK, HOST, WIRE_LIMIT, FileRejected, Rejected, TransferError,
                       decode, encode, read_frame, validate_file, validate_text)


class Client:
    def __init__(self, transport, port):
        self.transport = transport
        self.sequence = 0
        self.reader = None
        self.socket = None
        if transport == "TCP":
            self.socket = socket.create_connection((HOST, port), 5)
            self.reader = self.socket.makefile("rb")
        elif transport == "UDP":
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            self.socket.settimeout(3)
            try:
                self.socket.connect((HOST, port))
            except OSError:
                self.close()
                raise
        else:
            raise ValueError("请选择 TCP 或 UDP。")

    def request(self, action, **fields):
        if self.socket is None:
            raise ConnectionError("会话已关闭，请重新登录。")
        body = dict(fields, action=action)
        if self.transport == "TCP":
            self.socket.sendall(encode(body) + b"\n")
            return self.receive_tcp()
        self.sequence += 1
        body["id"] = self.sequence
        self.socket.send(encode(body))
        reply = decode(self.socket.recv(WIRE_LIMIT + 1))
        if reply.get("id") != self.sequence:
            raise ConnectionError("应答与请求不匹配，请重新登录。")
        return self.check(reply)

    def receive_tcp(self):
        return self.check(read_frame(self.reader))

    @staticmethod
    def check(reply):
        if reply.get("ok") is not True:
            raise Rejected(reply.get("error", "服务端拒绝请求。"))
        return reply

    def login(self, user, password):
        self.request("login", user=user, password=password)

    def logout(self):
        self.request("logout")

    def send_text(self, text):
        return self.request("text", text=validate_text(text, self.transport))["text"]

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
                    raise TransferError("接收文件的长度或 SHA-256 不匹配。")
            except (OSError, Rejected):
                self.close()
                raise
            return reply["name"], size, reply["sha256"]

    def close(self):
        if self.reader is not None:
            self.reader.close()
            self.reader = None
        if self.socket is not None:
            self.socket.close()
            self.socket = None

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()
