"""Host telemetry written by the poste agent to ``/var/log/lab/poste/agent.jsonl``.

The poste (an ordinary Linux user workstation) is observed by a lightweight
agent that logs two kinds of host activity, one JSON object per line:

- ``new_process``   a process that just started (pid, ppid, user, exe, cmdline);
- ``outbound_conn`` a connection the host opened to the outside (dest ip/port).

These event types match the vocabulary proposed for the SIEM in
``A-DECIDER.md`` (3.3). The exact field names of this raw log are the lab's and
still need domaine A's confirmation for the parser (see ``A-DECIDER.md`` and
``lab/TODO.md``). The SIEM reads this file; only the scorer reads the ground
truth. All of this stays on the isolated lab network.
"""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path

# Required type-specific fields, in the order they appear on the log line.
_FIELDS: dict[str, tuple[str, ...]] = {
    "new_process": ("pid", "ppid", "user", "exe", "cmdline"),
    "outbound_conn": ("pid", "proc", "dest_ip", "dest_port", "proto"),
}


@dataclass(frozen=True)
class HostEvent:
    """One line of host telemetry. ``data`` holds the type-specific fields."""

    type: str
    timestamp_ms: int
    host: str
    data: dict

    def _validate(self) -> None:
        if self.type not in _FIELDS:
            known = ", ".join(sorted(_FIELDS))
            raise ValueError(f"unknown event type '{self.type}'; known: {known}")
        if not isinstance(self.timestamp_ms, int) or self.timestamp_ms < 0:
            raise ValueError("timestamp_ms must be an epoch in ms (>= 0)")
        if not isinstance(self.host, str) or not self.host.strip():
            raise ValueError("host must be a non-empty string")
        for field in _FIELDS[self.type]:
            if field not in self.data:
                raise ValueError(f"event '{self.type}' is missing field '{field}'")

    def to_dict(self) -> dict:
        """Ordered flat dict: common fields, then the type's fields."""
        self._validate()
        record = {"type": self.type, "timestamp_ms": self.timestamp_ms, "host": self.host}
        for field in _FIELDS[self.type]:
            record[field] = self.data[field]
        return record

    def to_json(self) -> str:
        """Compact single-line JSON (one JSON Lines entry, no trailing newline)."""
        return json.dumps(self.to_dict(), separators=(",", ":"))


def new_process(
    *, timestamp_ms: int, host: str, pid: int, ppid: int, user: str, exe: str, cmdline: str
) -> HostEvent:
    event = HostEvent(
        type="new_process",
        timestamp_ms=timestamp_ms,
        host=host,
        data={"pid": pid, "ppid": ppid, "user": user, "exe": exe, "cmdline": cmdline},
    )
    event._validate()
    return event


def outbound_conn(
    *, timestamp_ms: int, host: str, pid: int, proc: str, dest_ip: str, dest_port: int, proto: str
) -> HostEvent:
    event = HostEvent(
        type="outbound_conn",
        timestamp_ms=timestamp_ms,
        host=host,
        data={"pid": pid, "proc": proc, "dest_ip": dest_ip, "dest_port": dest_port, "proto": proto},
    )
    event._validate()
    return event


def write_event(event: HostEvent, path: Path) -> None:
    """Append ``event`` as one JSON line, creating parent directories."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a", encoding="utf-8") as handle:
        handle.write(event.to_json() + "\n")
