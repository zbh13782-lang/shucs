from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
import sys
import webbrowser


class Handler(BaseHTTPRequestHandler):
    def reply(self, code, data, mime):
        self.send_response(code)
        self.send_header("Content-Type", mime + "; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path != "/":
            return self.send_error(404)
        self.reply(200, Path(__file__).with_name("index.html").read_bytes(),
                   "text/html")

    def do_POST(self):
        size = self.headers.get("Content-Length", "")
        if self.path != "/run" or not size.isdecimal() or int(size) > 65536:
            return self.send_error(400)
        data = self.rfile.read(int(size)).split()
        if not data or len(data) > 2001 or not data[-1].isdigit():
            return self.send_error(400)
        if len(data[-1]) > 3 or not 1 <= int(data[-1]) <= 64:
            return self.send_error(400)
        raw = str(len(data) - 1).encode() + b" " + b" ".join(data)
        job = run([self.server.exe, "--trace"], input=raw, capture_output=True)
        if job.returncode:
            return self.reply(400, job.stderr, "text/plain")
        self.reply(200, job.stdout, "text/plain")


def main():
    with TemporaryDirectory() as tmp, HTTPServer(("127.0.0.1", 0), Handler) as server:
        server.exe = str(Path(tmp) / "paging")
        src = Path(__file__).with_name("main.cpp")
        run(["c++", "-std=c++11", "-O2", str(src), "-o", server.exe], check=True)
        url = f"http://127.0.0.1:{server.server_port}/"
        print(url, flush=True)
        if "--no-browser" not in sys.argv:
            webbrowser.open(url)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
