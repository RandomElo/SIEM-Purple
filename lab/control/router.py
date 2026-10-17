"""Pure request routing for the lab-control API.

Kept free of sockets and Docker so it can be unit-tested directly: given a
method, path and body it returns a :class:`Response`, delegating the real work
to an ``actions`` object (see :mod:`control.actions`).
"""

from __future__ import annotations

import json
from dataclasses import dataclass


@dataclass
class Response:
    status: int
    body: bytes
    content_type: str = "application/json"


def _json(status: int, payload) -> Response:
    return Response(status=status, body=json.dumps(payload).encode("utf-8"))


def handle(method: str, path: str, body: bytes, actions) -> Response:
    if method == "GET" and path == "/api/machines":
        return _json(200, actions.list_machines())

    if method == "GET" and path == "/api/scenarios":
        return _json(200, actions.list_scenarios())

    if method == "GET" and path == "/api/chains":
        return _json(200, actions.list_chains())

    if method == "GET" and path == "/api/status":
        return _json(200, actions.list_status())

    if method == "GET" and path == "/api/events":
        return _json(200, actions.list_events())

    if method == "POST" and path in ("/api/deploy", "/api/scenario", "/api/chain"):
        try:
            data = json.loads(body or b"{}")
        except json.JSONDecodeError:
            return _json(400, {"error": "invalid JSON body"})
        name = data.get("name")
        if not name:
            return _json(400, {"error": "missing 'name'"})
        try:
            if path == "/api/deploy":
                return _json(200, actions.deploy(name))
            if path == "/api/chain":
                return _json(200, actions.run_chain(name))
            params = data.get("params") if isinstance(data.get("params"), dict) else None
            return _json(200, actions.run_scenario(name, params))
        except ValueError as error:
            # Expected operational problem (unknown name, Docker not ready, ...).
            return _json(400, {"error": str(error)})
        except Exception as error:  # noqa: BLE001 - never leak a raw 500/traceback
            return _json(500, {"error": f"erreur inattendue : {error}"})

    return _json(404, {"error": "not found"})
