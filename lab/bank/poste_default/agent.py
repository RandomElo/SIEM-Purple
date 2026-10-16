#!/usr/bin/env python3
"""Host agent for the poste: the thin, untestable shell around lib.poste_agent.

It polls ``/proc`` and feeds snapshots to the tested pure logic
(``lib.poste_agent`` + ``lib.host_telemetry``), appending host telemetry to
``/var/log/lab/poste/agent.jsonl`` for the SIEM to read. Reading ``/proc`` and
the polling loop live here on purpose; the real integration test exercises them.
"""

from __future__ import annotations

import os
import pwd
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from lib.host_telemetry import write_event  # noqa: E402
from lib.poste_agent import diff_processes, outbound_events, parse_proc_net_tcp  # noqa: E402

HOST = os.environ.get("POSTE_HOST", "cible-poste")
LOG_PATH = Path(os.environ.get("LAB_AGENT_LOG", "/var/log/lab/poste/agent.jsonl"))
INTERVAL_S = float(os.environ.get("AGENT_INTERVAL_S", "0.2"))
PROC = Path(os.environ.get("AGENT_PROC", "/proc"))


def _now_ms() -> int:
    return int(time.time() * 1000)


def _read_process(pid: int) -> dict | None:
    base = PROC / str(pid)
    try:
        status = (base / "status").read_text(encoding="utf-8", errors="replace")
        ppid, uid = 0, 0
        for line in status.splitlines():
            if line.startswith("PPid:"):
                ppid = int(line.split()[1])
            elif line.startswith("Uid:"):
                uid = int(line.split()[1])
        try:
            user = pwd.getpwuid(uid).pw_name
        except KeyError:
            user = str(uid)
        try:
            exe = os.readlink(base / "exe")
        except OSError:
            exe = "?"
        raw = (base / "cmdline").read_bytes()
        cmdline = raw.replace(b"\0", b" ").decode("utf-8", "replace").strip() or exe
        return {"ppid": ppid, "user": user, "exe": exe, "cmdline": cmdline}
    except (OSError, ValueError):
        return None  # process vanished mid-read


def _snapshot() -> dict:
    snapshot = {}
    for entry in PROC.iterdir():
        if not entry.name.isdigit():
            continue
        info = _read_process(int(entry.name))
        if info is not None:
            snapshot[int(entry.name)] = info
    return snapshot


def _socket_inodes() -> dict:
    """Map socket inode -> (pid, proc name) from /proc/<pid>/fd, best effort."""
    resolve = {}
    for entry in PROC.iterdir():
        if not entry.name.isdigit():
            continue
        pid = int(entry.name)
        fd_dir = entry / "fd"
        try:
            names = list(fd_dir.iterdir())
            proc = (entry / "comm").read_text(encoding="utf-8").strip()
        except OSError:
            continue
        for fd in names:
            try:
                target = os.readlink(fd)
            except OSError:
                continue
            if target.startswith("socket:["):
                resolve[int(target[8:-1])] = (pid, proc)
    return resolve


def _tcp_text() -> str:
    text = ""
    for name in ("net/tcp", "net/tcp6"):
        try:
            text += (PROC / name).read_text(encoding="utf-8")
        except OSError:
            pass
    return text


def run_once(previous: dict, seen_conns: set) -> dict:
    """One poll: emit new processes and newly seen outbound connections."""
    now = _now_ms()
    current = _snapshot()
    for event in diff_processes(previous, current, host=HOST, now_ms=now):
        write_event(event, LOG_PATH)

    resolve = _socket_inodes()
    conns = parse_proc_net_tcp(_tcp_text())
    for event in outbound_events(conns, host=HOST, now_ms=now, resolve=resolve):
        key = (event.data["dest_ip"], event.data["dest_port"], event.data["pid"])
        if key in seen_conns:
            continue
        seen_conns.add(key)
        write_event(event, LOG_PATH)
    return current


def main() -> int:
    LOG_PATH.parent.mkdir(parents=True, exist_ok=True)
    previous = _snapshot()
    seen_conns: set = set()
    while True:
        try:
            previous = run_once(previous, seen_conns)
        except Exception as error:  # keep the agent alive whatever happens
            print(f"agent: {error}", file=sys.stderr)
        time.sleep(INTERVAL_S)


if __name__ == "__main__":
    raise SystemExit(main())
