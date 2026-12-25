import queue
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

try:
    import tkinter as tk
    from tkinter import filedialog, ttk
except ImportError:
    sys.exit("当前 Python 未安装 Tkinter。请双击同目录的「启动实验2.command」。")

from src.client import Client
from src.protocol import DEMO_USER, HOST, PORTS, Rejected
from src.server import LabServer

ROOT = Path(__file__).resolve().parent


class LabWindow:
    def __init__(self, window, receive_dir):
        self.window = window
        self.jobs = ThreadPoolExecutor(max_workers=1)
        self.events = queue.SimpleQueue()
        self.server = None
        self.client = None
        self.pending = None
        self.closing = False

        window.title("实验 2：Socket 通信")
        window.geometry("780x580")
        window.minsize(650, 500)
        window.columnconfigure(0, weight=1)
        window.rowconfigure(4, weight=1)
        window.protocol("WM_DELETE_WINDOW", self.close)

        self.transport = tk.StringVar(value="TCP")
        self.port = tk.StringVar(value=str(PORTS["TCP"]))
        self.directory = tk.StringVar(value=str(receive_dir))
        self.username = tk.StringVar(value=DEMO_USER)
        self.password = tk.StringVar()
        self.message = tk.StringVar()
        self.status = tk.StringVar(value="请选择协议，并启动服务端。")

        settings = ttk.LabelFrame(window, text=f"连接设置（{HOST}）", padding=10)
        settings.grid(row=0, column=0, sticky="ew", padx=14, pady=(12, 5))
        modes = ttk.Combobox(settings, textvariable=self.transport, values=("TCP", "UDP"),
                             state="readonly", width=7)
        modes.pack(side="left")
        modes.bind("<<ComboboxSelected>>", self.change_transport)
        ttk.Label(settings, text="端口").pack(side="left", padx=(14, 5))
        port = ttk.Entry(settings, textvariable=self.port, width=8)
        port.pack(side="left")
        ttk.Label(settings, text="TCP 支持文件传输，UDP 支持文本回显。").pack(side="left", padx=14)
        self.modes, self.port_input = modes, port

        server_panel = ttk.LabelFrame(window, text="服务端", padding=10)
        server_panel.grid(row=1, column=0, sticky="ew", padx=14, pady=5)
        self.start_button = self.button(server_panel, "启动服务端", self.start_server)
        self.stop_button = self.button(server_panel, "停止服务端", self.stop_server)
        self.drop_button = self.button(server_panel, "结束会话", self.drop_clients)
        self.dir_button = self.button(server_panel, "选择接收目录…", self.choose_directory)
        ttk.Label(server_panel, textvariable=self.directory, width=40).pack(side="left", fill="x", expand=True)

        client_panel = ttk.LabelFrame(window, text="客户端", padding=10)
        client_panel.grid(row=2, column=0, sticky="ew", padx=14, pady=5)
        ttk.Label(client_panel, text="用户名").grid(row=0, column=0, padx=3)
        ttk.Entry(client_panel, textvariable=self.username, width=10).grid(row=0, column=1, sticky="w")
        ttk.Label(client_panel, text="口令").grid(row=0, column=2, padx=(10, 3))
        pw = ttk.Entry(client_panel, textvariable=self.password, show="*", width=13)
        pw.grid(row=0, column=3, sticky="w")
        pw.bind("<Return>", lambda _: self.login())
        self.login_button = ttk.Button(client_panel, text="登录", command=self.login)
        self.login_button.grid(row=0, column=4, padx=5)
        self.logout_button = ttk.Button(client_panel, text="退出登录", command=self.logout)
        self.logout_button.grid(row=0, column=5, padx=5)

        input_panel = ttk.Frame(window)
        input_panel.grid(row=3, column=0, sticky="ew", padx=14, pady=(7, 4))
        self.file_button = self.button(input_panel, "发送文件…", self.choose_file, side="right")
        self.send_button = self.button(input_panel, "发送文本", self.send_text, side="right")
        entry = ttk.Entry(input_panel, textvariable=self.message)
        entry.pack(side="left", fill="x", expand=True, padx=(0, 8))
        entry.bind("<Return>", lambda _: self.send_text())

        output = ttk.Frame(window)
        output.grid(row=4, column=0, sticky="nsew", padx=14, pady=5)
        self.log_view = tk.Text(output, wrap="word", state="disabled", height=10)
        scroll = ttk.Scrollbar(output, orient="vertical", command=self.log_view.yview)
        self.log_view.configure(yscrollcommand=scroll.set)
        scroll.pack(side="right", fill="y")
        self.log_view.pack(side="left", fill="both", expand=True)
        ttk.Label(window, textvariable=self.status).grid(row=5, column=0, sticky="w", padx=14, pady=(2, 12))
        self.log("可在同一窗口操作两端；也可另开一个窗口作为客户端。")
        self.refresh()
        window.after(30, self.poll)

    @staticmethod
    def button(parent, title, command, side="left"):
        button = ttk.Button(parent, text=title, command=command)
        button.pack(side=side, padx=(0, 6))
        return button

    def log(self, line):
        self.log_view.configure(state="normal")
        self.log_view.insert("end", f"{line}\n")
        self.log_view.configure(state="disabled")
        self.log_view.see("end")

    def submit(self, job, done, label, client_io=False):
        if self.pending is not None or self.closing:
            return
        self.pending = (self.jobs.submit(job), done, client_io)
        self.status.set(label)
        self.refresh()

    def poll(self):
        while not self.events.empty():
            self.log(self.events.get())
        if self.pending is not None:
            future, done, client_io = self.pending
            if future.done():
                self.pending = None
                try:
                    self.status.set("就绪")
                    done(future.result())
                except (OSError, ValueError) as exc:
                    if client_io and isinstance(exc, OSError) and self.client is not None:
                        self.client.close()
                        self.client = None
                    message = "连接或读写超时。" if isinstance(exc, TimeoutError) else str(exc)
                    self.status.set(message)
                    self.log(f"操作失败：{message}")
                self.refresh()
        if self.closing and self.pending is None:
            self.finish_close()
            return
        self.window.after(30, self.poll)

    def refresh(self):
        busy = self.pending is not None or self.closing
        connected = self.client is not None
        running = self.server is not None
        for item, allowed in ((self.start_button, not running), (self.stop_button, running),
                              (self.drop_button, running), (self.dir_button, not running),
                              (self.login_button, not connected), (self.logout_button, connected),
                              (self.send_button, connected),
                              (self.file_button, connected and self.transport.get() == "TCP"),
                              (self.port_input, not running and not connected)):
            item.state(["!disabled" if allowed and not busy else "disabled"])
        self.modes.configure(state="disabled" if busy or running or connected else "readonly")

    def change_transport(self, _):
        self.port.set(str(PORTS[self.transport.get()]))
        self.refresh()

    def address(self, server=False):
        try:
            port = int(self.port.get())
            if (0 if server else 1) <= port <= 65535:
                return self.transport.get(), port
        except ValueError:
            pass
        self.status.set("请输入有效端口。")
        return None

    def choose_directory(self):
        path = filedialog.askdirectory(parent=self.window, mustexist=True)
        if path:
            self.directory.set(path)

    def start_server(self):
        address = self.address(server=True)
        if address is None:
            return
        transport, port = address
        directory = Path(self.directory.get())

        def start():
            directory.mkdir(parents=True, exist_ok=True)
            return LabServer(transport, port, directory, self.events.put)

        def started(server):
            self.server = server
            self.port.set(str(server.port))
            self.status.set(f"服务端正在监听 {HOST}:{server.port}")

        self.submit(start, started, "正在启动服务端…")

    def disconnect_local_client(self):
        if self.client is not None:
            self.client.close()
            self.client = None
            self.log("本窗口客户端已断开")

    def stop_server(self):
        if self.server is None:
            return

        def stopped(_):
            self.server = None
            self.disconnect_local_client()

        self.submit(self.server.close, stopped, "正在停止服务端…")

    def drop_clients(self):
        if self.server is not None:
            self.submit(self.server.drop_clients, lambda _: self.disconnect_local_client(), "正在结束会话…")

    def login(self):
        if self.client is not None or self.pending is not None:
            return
        address = self.address()
        if address is None:
            return
        transport, port = address
        user, password = self.username.get(), self.password.get()
        self.password.set("")

        def connect():
            client = Client(transport, port)
            try:
                client.login(user, password)
            except (OSError, Rejected):
                client.close()
                raise
            return client

        def logged_in(client):
            self.client = client
            self.log(f"{transport} 客户端已登录")

        self.submit(connect, logged_in, "正在登录…")

    def logout(self):
        client = self.client
        if client is None:
            return

        def disconnect():
            try:
                client.logout()
            except (OSError, Rejected):
                pass
            finally:
                client.close()

        def disconnected(_):
            self.client = None
            self.log("客户端已退出")

        self.submit(disconnect, disconnected, "正在退出…")

    def send_text(self):
        if self.client is None or self.pending is not None:
            return
        client, message = self.client, self.message.get()

        def echoed(reply):
            self.message.set("")
            self.log(f"发送：{message}\n回显：{reply}")

        self.submit(lambda: client.send_text(message), echoed, "正在等待回显…", client_io=True)

    def choose_file(self):
        if self.client is None or self.transport.get() != "TCP":
            return
        path = filedialog.askopenfilename(parent=self.window, title="选择要发送的文件")
        if path:
            self.send_file(path)

    def send_file(self, path):
        if self.client is None or self.transport.get() != "TCP":
            return
        client = self.client

        def delivered(result):
            name, size, digest = result
            self.log(f"发送成功：{name}（{size} 字节）\nSHA-256：{digest}")

        self.submit(lambda: client.send_file(Path(path)), delivered, "正在发送文件…", client_io=True)

    def close(self):
        self.closing = True
        self.status.set("正在关闭…")
        self.refresh()

    def finish_close(self):
        if self.client is not None:
            try:
                self.client.logout()
            except (OSError, Rejected):
                pass
            self.client.close()
        if self.server is not None:
            self.server.close()
        self.jobs.shutdown(wait=False)
        self.window.destroy()


def main():
    window = tk.Tk()
    LabWindow(window, ROOT / "接收文件")
    window.mainloop()


if __name__ == "__main__":
    main()
