import hashlib
import hmac
import os
import socket
import socketserver
import tempfile
from pathlib import Path
from threading import Lock, Thread

from .protocol import (CHUNK, DEMO_USER, HOST, WIRE_LIMIT, Rejected,
                       TransferError, decode, demo_password, encode, read_frame,
                       validate_file, validate_text)


def send_frame(sock, message):
    sock.sendall(encode(message) + b"\n")


def authenticated(message):
    user, password = message.get("user"), message.get("password")
    expected = demo_password()
    return (bool(expected) and user == DEMO_USER and isinstance(password, str)
            and hmac.compare_digest(password.encode("utf-8", "surrogatepass"), expected.encode()))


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
                    send_frame(sock, reply)
        except OSError:
            pass
        except Rejected:
            pass
        finally:
            with owner.lock:
                owner.tcp_clients.discard(sock)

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
        if token is not None:
            sock.sendto(encode(dict(reply, id=token)), self.client_address)


class TcpServer(socketserver.ThreadingTCPServer):
    allow_reuse_address = True


class UdpServer(socketserver.UDPServer):
    max_packet_size = WIRE_LIMIT + 1


class LabServer:
    def __init__(self, transport, port, directory, log):
        self.transport = transport
        self.directory = Path(directory).resolve(strict=True)
        if not self.directory.is_dir():
            raise ValueError("请选择接收目录。")
        self.log = log
        self.lock = Lock()
        self.tcp_clients = set()
        self.udp_clients = set()
        self.closing = False
        service, handler = {"TCP": (TcpServer, TcpRequest), "UDP": (UdpServer, UdpRequest)}[transport]
        self.service = service((HOST, port), handler)
        self.service.owner = self
        self.port = self.service.server_address[1]
        self.thread = Thread(target=self.service.serve_forever, kwargs={"poll_interval": 0.05}, daemon=True)
        self.thread.start()
        self.log(f"READY {transport} {HOST}:{self.port}")

    def drop_clients(self):
        with self.lock:
            self.udp_clients.clear()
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
