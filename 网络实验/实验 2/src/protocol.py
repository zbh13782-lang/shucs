import json
import os
from pathlib import Path

HOST = "127.0.0.1"
PORTS = {"TCP": 5002, "UDP": 5001}
DEMO_USER = 'zzz'


def demo_password():
    return os.environ.get("LAB_PASSWORD", "")


TEXT_LIMITS = {"TCP": 4092, "UDP": 1000}
WIRE_LIMIT = 16384
FILE_LIMIT = 25 * 1024 * 1024
CHUNK = 64 * 1024


class Rejected(ValueError):
    pass


class FileRejected(Rejected):
    pass


class TransferError(ConnectionError):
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


def read_frame(reader):
    line = reader.readline(WIRE_LIMIT + 2)
    if not line:
        raise ConnectionError("服务端已关闭连接。")
    if not line.endswith(b"\n") or len(line) > WIRE_LIMIT + 1:
        raise ConnectionError("TCP 消息边界无效。")
    return decode(line[:-1])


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


def validate_file(name, size):
    if (not isinstance(name, str) or not name or name in (".", "..")
            or any(c in name for c in ("/", "\\", ":"))
            or any(ord(c) < 32 or 0xD800 <= ord(c) <= 0xDFFF for c in name)
            or len(name.encode("utf-8")) > 220 or Path(name).name != name):
        raise FileRejected("文件名无效或过长。")
    if type(size) is not int or not 0 <= size <= FILE_LIMIT:
        raise FileRejected("单个文件最多 25 MiB。")
