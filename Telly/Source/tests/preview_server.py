"""Loopback-only UI acceptance test. No filesystem routes, uploads or outside network."""
from socketserver import TCPServer
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from time import monotonic
preview=(Path(__file__).resolve().parents[1]/"Preview.html").read_bytes()
class TestPage(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path not in ("/","/phone") or self.headers.get("Host")!="127.0.0.1:18943":
            self.send_error(404);return
        data=preview
        if self.path=="/phone":
            data=b'<!doctype html><meta charset="utf-8"><style>body{margin:0}iframe{border:0}</style><iframe width="390" height="844" src="/"></iframe>'
        self.send_response(200)
        self.send_header("Content-Type","text/html; charset=utf-8")
        self.send_header("Content-Length",str(len(data)))
        self.send_header("Cache-Control","no-store")
        self.send_header("Permissions-Policy","microphone=(),camera=(),geolocation=(),usb=()")
        self.end_headers()
        self.wfile.write(data)
    def log_message(self,*args):pass
class Loopback(HTTPServer):
    def server_bind(self):
        TCPServer.server_bind(self)
        self.server_name="127.0.0.1"
        self.server_port=18943
with Loopback(("127.0.0.1",18943),TestPage) as server:
    server.timeout=1
    stop=monotonic()+240
    print("Preview test on http://127.0.0.1:18943/",flush=True)
    while monotonic()<stop:server.handle_request()
