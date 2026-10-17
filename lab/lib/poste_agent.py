"""Pure logic of the poste host agent.

The agent (see ``bank/poste_default/agent.py``) polls ``/proc`` and turns what
it sees into host telemetry (``lib/host_telemetry``). This module holds the two
pure pieces, so they are unit-tested without touching the real ``/proc``:

- :func:`diff_processes` turns two process snapshots into ``new_process`` events;
- :func:`parse_proc_net_tcp` / :func:`outbound_events` turn the kernel's TCP
  table into ``outbound_conn`` events.

Reading ``/proc`` and the polling loop stay in the agent script (the irreducible
untested shell), verified by the real integration test.
"""

from __future__ import annotations

from dataclasses import dataclass

from lib.host_telemetry import HostEvent, new_process, outbound_conn

# TCP states (from the kernel) we treat as an outbound connection of interest.
# Besides live connections (ESTABLISHED, SYN_SENT) we also keep closing and
# recently-closed states: a short connection (beacon, download) can open and
# close between two polls, but it lingers in FIN_WAIT/TIME_WAIT/CLOSE_WAIT long
# enough to still be captured, so the polling agent no longer misses it.
_OUTBOUND_STATES = {
    "01",  # ESTABLISHED
    "02",  # SYN_SENT
    "04",  # FIN_WAIT1
    "05",  # FIN_WAIT2
    "06",  # TIME_WAIT
    "08",  # CLOSE_WAIT
}


def diff_processes(before: dict, after: dict, *, host: str, now_ms: int) -> list[HostEvent]:
    """One ``new_process`` event per pid present in ``after`` but not ``before``."""
    events = []
    for pid in sorted(set(after) - set(before)):
        info = after[pid]
        events.append(
            new_process(
                timestamp_ms=now_ms,
                host=host,
                pid=pid,
                ppid=info.get("ppid", 0),
                user=info.get("user", "?"),
                exe=info.get("exe", "?"),
                cmdline=info.get("cmdline", "?"),
            )
        )
    return events


@dataclass(frozen=True)
class Conn:
    local_ip: str
    local_port: int
    rem_ip: str
    rem_port: int
    state: str
    inode: int


def _hex_ip(token: str) -> str:
    """Little-endian 8-hex-digit address (as in /proc/net/tcp) to dotted quad."""
    octets = [int(token[i : i + 2], 16) for i in range(0, 8, 2)]
    return ".".join(str(o) for o in reversed(octets))


def _endpoint(token: str) -> tuple[str, int]:
    addr, port = token.split(":")
    return _hex_ip(addr), int(port, 16)


def parse_proc_net_tcp(text: str) -> list[Conn]:
    """Parse a ``/proc/net/tcp`` dump into connection records (header skipped)."""
    conns = []
    for line in text.splitlines():
        parts = line.split()
        if len(parts) < 10 or not parts[0].rstrip(":").isdigit():
            continue  # header or malformed line
        local_ip, local_port = _endpoint(parts[1])
        rem_ip, rem_port = _endpoint(parts[2])
        conns.append(
            Conn(
                local_ip=local_ip,
                local_port=local_port,
                rem_ip=rem_ip,
                rem_port=rem_port,
                state=parts[3],
                inode=int(parts[9]),
            )
        )
    return conns


def outbound_events(
    conns: list[Conn], *, host: str, now_ms: int, resolve: dict | None = None
) -> list[HostEvent]:
    """``outbound_conn`` events for connections leaving the host.

    Keeps TCP connections in an outbound state with a real remote address, and
    drops listeners (remote 0.0.0.0:0). ``resolve`` maps a socket inode to a
    ``(pid, proc)`` pair when the agent could tie it to a process.
    """
    resolve = resolve or {}
    events = []
    for conn in conns:
        if conn.state not in _OUTBOUND_STATES:
            continue
        if conn.rem_ip == "0.0.0.0" or conn.rem_port == 0:
            continue
        pid, proc = resolve.get(conn.inode, (0, "?"))
        events.append(
            outbound_conn(
                timestamp_ms=now_ms,
                host=host,
                pid=pid,
                proc=proc,
                dest_ip=conn.rem_ip,
                dest_port=conn.rem_port,
                proto="tcp",
            )
        )
    return events
