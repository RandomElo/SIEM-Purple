#!/usr/bin/env python3
"""Lab-control web server: a local page to deploy a target and run an attack.

Standard-library only (no install). Serves the control page at ``/`` and the
JSON API at ``/api/*`` (see :mod:`control.router`). It shells out to
``deploy.sh`` and the scenario scripts, so it runs on the host, next to Docker,
and binds to localhost only.

    python3 control/server.py            # http://127.0.0.1:8090
    LAB_CONTROL_ADDR=0.0.0.0 LAB_CONTROL_PORT=9000 python3 control/server.py
"""

from __future__ import annotations

import json
import os
import socket
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from control.actions import LabActions  # noqa: E402
from control.router import handle  # noqa: E402

STATIC_DIR = Path(__file__).resolve().parent / "static"


def _lan_ip() -> str | None:
    """Best-effort LAN address of this host (no packet is actually sent)."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.connect(("8.8.8.8", 80))
        return sock.getsockname()[0]
    except OSError:
        return None
    finally:
        sock.close()


def startup_urls(addr: str, port: int) -> list[str]:
    """URLs where the control page is reachable, for the startup banner."""
    urls = [f"http://127.0.0.1:{port}"]
    ip = _lan_ip()
    if ip and ip != "127.0.0.1":
        urls.append(f"http://{ip}:{port}")
    return urls


def make_handler(actions: LabActions):
    class Handler(BaseHTTPRequestHandler):
        def _send(self, status, body, content_type):
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def _serve_static(self):
            name = "index.html" if self.path in ("/", "") else self.path.lstrip("/")
            target = (STATIC_DIR / name).resolve()
            if STATIC_DIR not in target.parents or not target.is_file():
                self._send(404, b"not found", "text/plain")
                return
            ctype = "text/html" if target.suffix == ".html" else "text/plain"
            self._send(200, target.read_bytes(), ctype)

        def _fail(self, error):
            body = json.dumps({"error": f"erreur serveur : {error}"}).encode()
            self._send(500, body, "application/json")

        def do_GET(self):
            try:
                if self.path.startswith("/api/"):
                    resp = handle("GET", self.path, b"", actions)
                    self._send(resp.status, resp.body, resp.content_type)
                else:
                    self._serve_static()
            except Exception as error:  # noqa: BLE001 - always answer with JSON
                self._fail(error)

        def do_POST(self):
            try:
                length = int(self.headers.get("Content-Length", 0))
                body = self.rfile.read(length) if length else b""
                resp = handle("POST", self.path, body, actions)
                self._send(resp.status, resp.body, resp.content_type)
            except Exception as error:  # noqa: BLE001 - always answer with JSON
                self._fail(error)

        def log_message(self, *args):  # keep the console quiet
            pass

    return Handler


def main() -> int:
    addr = os.environ.get("LAB_CONTROL_ADDR", "0.0.0.0")
    port = int(os.environ.get("LAB_CONTROL_PORT", "8090"))

    def spawn(fn):  # run a long task (a chain) off the request thread
        threading.Thread(target=fn, daemon=True).start()

    server = ThreadingHTTPServer((addr, port), make_handler(LabActions(spawn=spawn)))
    urls = startup_urls(addr, port)
    print("\n  Interface du labo prête, ouvre :")
    print(f"    local   {urls[0]}")
    if len(urls) > 1:
        print(f"    réseau  {urls[1]}")
    print("  (Ctrl-C pour arrêter)\n")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
