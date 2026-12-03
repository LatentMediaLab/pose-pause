
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from threading import Lock

HOST = "0.0.0.0"
PORT = 8000

latest_frame = b""
frame_lock = Lock()


class LiveHandler(BaseHTTPRequestHandler):

    def do_POST(self):
        global latest_frame

        if self.path != "/frame":
            self.send_error(404)
            return

        try:
            length = int(self.headers.get("Content-Length", "0"))

            if length <= 0 or length > 200000:
                self.send_error(400)
                return

            data = self.rfile.read(length)

            # JPEGの開始・終了マーカーを確認
            if not (data.startswith(b"\xff\xd8")
                    and data.endswith(b"\xff\xd9")):
                self.send_error(400)
                return

            # 最新画像だけをメモリに保持
            with frame_lock:
                latest_frame = data

            self.send_response(204)
            self.end_headers()

        except Exception:
            self.send_error(500)

    def do_GET(self):

        if self.path != "/live.jpg":
            self.send_error(404)
            return

        with frame_lock:
            data = latest_frame

        if not data:
            self.send_error(503, "No frame yet")
            return

        self.send_response(200)
        self.send_header("Content-Type", "image/jpeg")
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store, no-cache")
        self.end_headers()

        self.wfile.write(data)

    def log_message(self, format, *args):
        # アクセスログを大量に表示しない
        pass


server = ThreadingHTTPServer((HOST, PORT), LiveHandler)
server.daemon_threads = True

print("Live server started on port 8000")

try:
    server.serve_forever()
except KeyboardInterrupt:
    print("Server stopped")
    server.server_close()
