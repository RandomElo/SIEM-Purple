#!/usr/bin/env python3
"""Host agent for the poste: the thin, untestable shell around lib.poste_agent.

It polls ``/proc`` and feeds snapshots to the tested pure logic
(``lib.poste_agent`` + ``lib.host_telemetry``), appending host telemetry to
``/var/log/lab/poste/agent.jsonl`` for the SIEM to read. Reading ``/proc`` and
the polling loop live here on purpose; the real integration test exercises them.

It also listens on a Unix datagram socket for the exec hook
(``exec_hook.c``, loaded in every process via ``/etc/ld.so.preload``): the
poll alone misses most short-lived commands and many outbound connections
(refused, or too brief to still be there at the next poll), so the hook
reports each exec and each connect() call the moment it happens
(contracts/lab.md).
"""

from __future__ import annotations

import os
import pwd
import select
import socket
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from lib.host_telemetry import write_event  # noqa: E402
from lib.poste_agent import (  # noqa: E402
    conn_event_from_datagram,
    diff_processes,
    exec_event_from_datagram,
    merge_exec_into_snapshot,
    outbound_events,
    parse_proc_net_tcp,
)

HOST = os.environ.get("POSTE_HOST", "cible-poste")
LOG_PATH = Path(os.environ.get("LAB_AGENT_LOG", "/var/log/lab/poste/agent.jsonl"))
INTERVAL_S = float(os.environ.get("AGENT_INTERVAL_S", "0.2"))
PROC = Path(os.environ.get("AGENT_PROC", "/proc"))
EXEC_HOOK_SOCKET_PATH = Path(os.environ.get("EXEC_HOOK_SOCKET_PATH", "/run/poste-agent/exec.sock"))
EXEC_HOOK_DATAGRAM_MAX = 4096


def _user_lookup(uid: int) -> str:
    return pwd.getpwuid(uid).pw_name


def open_exec_hook_socket() -> socket.socket | None:
    """Binds the exec hook's datagram socket, or None if that fails (the
    agent still works from polling alone, just blind to short-lived
    commands)."""
    try:
        EXEC_HOOK_SOCKET_PATH.parent.mkdir(parents=True, exist_ok=True)
        if EXEC_HOOK_SOCKET_PATH.exists():
            EXEC_HOOK_SOCKET_PATH.unlink()
        hook_socket = socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM)
        hook_socket.bind(str(EXEC_HOOK_SOCKET_PATH))
        os.chmod(EXEC_HOOK_SOCKET_PATH, 0o666)  # every poste process must reach it
        hook_socket.setblocking(False)
        return hook_socket
    except OSError as error:
        print(f"agent: exec hook socket unavailable: {error}", file=sys.stderr)
        return None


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


def drain_exec_hook_socket(hook_socket: socket.socket, previous: dict, seen_conns: set) -> dict:
    """Consumes every exec-hook datagram waiting on `hook_socket`: an exec
    datagram writes a ``new_process`` event and folds the pid into `previous`
    right away (so the next poll's diff does not report it again); a
    connect() datagram writes an ``outbound_conn`` event and marks it in
    `seen_conns` (so the next poll's own TCP-table scan does not duplicate
    it). Returns the updated snapshot."""
    while True:
        try:
            payload = hook_socket.recv(EXEC_HOOK_DATAGRAM_MAX)
        except BlockingIOError:
            return previous
        except OSError as error:
            print(f"agent: exec hook read failed: {error}", file=sys.stderr)
            return previous

        now = _now_ms()

        exec_event = exec_event_from_datagram(
            payload, host=HOST, now_ms=now, self_pid=os.getpid(), user_lookup=_user_lookup
        )
        if exec_event is not None:
            write_event(exec_event, LOG_PATH)
            info = {k: v for k, v in exec_event.data.items() if k != "pid"}
            previous = merge_exec_into_snapshot(previous, exec_event.data["pid"], info)
            continue

        conn_event = conn_event_from_datagram(payload, host=HOST, now_ms=now)
        if conn_event is not None:
            write_event(conn_event, LOG_PATH)
            key = (conn_event.data["dest_ip"], conn_event.data["dest_port"],
                  conn_event.data["pid"])
            seen_conns.add(key)


def main() -> int:
    LOG_PATH.parent.mkdir(parents=True, exist_ok=True)
    previous = _snapshot()
    seen_conns: set = set()
    hook_socket = open_exec_hook_socket()

    while True:
        try:
            if hook_socket is not None:
                ready, _, _ = select.select([hook_socket], [], [], INTERVAL_S)
                if ready:
                    previous = drain_exec_hook_socket(hook_socket, previous, seen_conns)
            else:
                time.sleep(INTERVAL_S)
            previous = run_once(previous, seen_conns)
        except Exception as error:  # keep the agent alive whatever happens
            print(f"agent: {error}", file=sys.stderr)


if __name__ == "__main__":
    raise SystemExit(main())
