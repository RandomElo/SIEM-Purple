#!/usr/bin/env python3
"""C2 sink on the attacker box: accepts the poste's connect-backs so they reach
the ESTABLISHED state and the poste's host agent can observe them.

Dependency-free (standard library only). Listens on the ports the post-exploitation
payloads use and simply drains whatever arrives:

- 4444  raw TCP  (reverse shell)
- 9001  raw TCP  (data exfiltration)
- 8080  HTTP      (C2 beacon, staged download, cron check-in)

It never connects out and runs only on the isolated lab network. Received data
is discarded; nothing is executed.
"""

from __future__ import annotations

import socket
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

RAW_PORTS = (4444, 9001)
HTTP_PORT = 8080
STAGE2 = b"#!/bin/sh\n# lab marker payload, does nothing\nexit 0\n"


def _raw_listener(port: int) -> None:
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind(("0.0.0.0", port))
    server.listen(16)
    while True:
        conn, _ = server.accept()
        threading.Thread(target=_drain, args=(conn,), daemon=True).start()


def _drain(conn: socket.socket) -> None:
    with conn:
        try:
            while conn.recv(4096):
                pass
        except OSError:
            pass


class _C2Handler(BaseHTTPRequestHandler):
    def do_GET(self) -> None:  # noqa: N802 (http.server API)
        body = STAGE2 if self.path.startswith("/stage2") else b"ok\n"
        self.send_response(200)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_args) -> None:  # keep the sink quiet
        pass


def main() -> None:
    for port in RAW_PORTS:
        threading.Thread(target=_raw_listener, args=(port,), daemon=True).start()
    ThreadingHTTPServer(("0.0.0.0", HTTP_PORT), _C2Handler).serve_forever()


if __name__ == "__main__":
    main()
