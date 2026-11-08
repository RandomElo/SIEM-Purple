"""Shared writer/reader for the lab's events log (``control/events.jsonl``).

Used by the control panel's own actions (``control/actions.py``) and, as a
separate process, by ``bin/run_chain.py`` to report live step-by-step
progress while a chain runs - both need the exact same JSON-lines format so
the page's single ``/api/events`` feed can show everything in order.
"""

from __future__ import annotations

import json
import time
from pathlib import Path


def append_event(
    path: Path,
    kind: str,
    name: str,
    *,
    ok: bool = True,
    message: str = "",
    extra: dict | None = None,
    clock=lambda: int(time.time() * 1000),
) -> dict:
    """Append one event as a JSON line, creating the parent directory."""
    event = {"ts_ms": clock(), "kind": kind, "name": name, "ok": ok, "message": message}
    if extra:
        event.update(extra)

    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a", encoding="utf-8") as handle:
        handle.write(json.dumps(event) + "\n")
    return event


def read_events(path: Path, limit: int = 80) -> list[dict]:
    """Last ``limit`` events, newest first. Unparsable lines are skipped."""
    path = Path(path)
    if not path.exists():
        return []
    events = []
    for line in path.read_text(encoding="utf-8").splitlines()[-limit:]:
        try:
            events.append(json.loads(line))
        except ValueError:
            pass
    events.reverse()
    return events
