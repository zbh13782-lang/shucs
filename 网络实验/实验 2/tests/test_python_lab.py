import hashlib
import os
import tempfile
import unittest
from pathlib import Path

os.environ["LAB_PASSWORD"] = "lab-test-secret"

from src.client import Client
from src.protocol import DEMO_USER, FileRejected, Rejected, demo_password
from src.server import LabServer


class SocketLabTest(unittest.TestCase):
    def exercise(self, transport):
        with tempfile.TemporaryDirectory() as tmp:
            with LabServer(transport, 0, Path(tmp), lambda line: None) as server:
                with Client(transport, server.port) as client:
                    with self.assertRaises(Rejected):
                        client.send_text("未登录")
                    with self.assertRaises(Rejected):
                        client.login(DEMO_USER, demo_password() + "!")
                    client.login(DEMO_USER, demo_password())
                    text = "你好，Socket！\nMixed Case  "
                    self.assertEqual(client.send_text(text), text)
                    client.logout()
                    with self.assertRaises(Rejected):
                        client.send_text(text)
                    client.login(DEMO_USER, demo_password())
                    server.drop_clients()
                    with self.assertRaises((Rejected, ConnectionError)):
                        client.send_text(text)

    def test_tcp_echo(self):
        self.exercise("TCP")

    def test_udp_echo(self):
        self.exercise("UDP")

    def test_tcp_binary_file_and_same_name(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            out = root / "out"
            out.mkdir()
            sample = root / "实验 样本.bin"
            sample.write_bytes(bytes(range(256)) * 800 + b"\x00\xff")
            digest = hashlib.sha256(sample.read_bytes()).hexdigest()
            with LabServer("TCP", 0, out, print) as server, Client("TCP", server.port) as client:
                with self.assertRaises(Rejected):
                    client.send_file(sample)
                client.login(DEMO_USER, demo_password())
                first, size, remote_digest = client.send_file(sample)
                self.assertEqual((first, size, remote_digest), (sample.name, sample.stat().st_size, digest))
                second, _, _ = client.send_file(sample)
                self.assertNotEqual(first, second)
                for name in (first, second):
                    self.assertEqual((out / name).read_bytes(), sample.read_bytes())
                empty = root / "empty.txt"
                empty.touch()
                name, count, _ = client.send_file(empty)
                self.assertEqual((count, (out / name).read_bytes()), (0, b""))
                self.assertEqual(client.send_text("文件之后仍可通信"), "文件之后仍可通信")

    def test_udp_rejects_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            with LabServer("UDP", 0, Path(tmp), print) as server, Client("UDP", server.port) as client:
                client.login(DEMO_USER, demo_password())
                with self.assertRaises(FileRejected):
                    client.send_file(Path(tmp) / "not-read.txt")

    def test_interrupted_file_leaves_no_partial_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)
            with LabServer("TCP", 0, out, print) as server, Client("TCP", server.port) as client:
                client.login(DEMO_USER, demo_password())
                client.request("file", name="interrupted.bin", size=100)
                client.socket.sendall(b"partial")
                client.close()
            self.assertEqual(list(out.iterdir()), [])


if __name__ == "__main__":
    unittest.main()
