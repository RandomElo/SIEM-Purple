"""Tests of lib/poste_agent.py: the pure logic of the poste host agent.

The agent watches /proc for new processes and outbound connections and writes
host telemetry (lib/host_telemetry). Here we test the pure functions: the
snapshot diff and the /proc/net/tcp parsing. Reading /proc and the polling loop
are the thin untested shell, checked by the real integration test.
"""

import unittest

from lib.poste_agent import (
    conn_event_from_datagram,
    diff_processes,
    exec_event_from_datagram,
    merge_exec_into_snapshot,
    outbound_events,
    parse_proc_net_tcp,
)


class TestDiffProcesses(unittest.TestCase):
    def test_reports_only_newly_appeared_pids(self):
        before = {1: {"ppid": 0, "user": "root", "exe": "/sbin/init", "cmdline": "init"}}
        after = {
            1: {"ppid": 0, "user": "root", "exe": "/sbin/init", "cmdline": "init"},
            4242: {"ppid": 1, "user": "victime", "exe": "/bin/nc", "cmdline": "nc attaquant 4444"},
        }
        events = diff_processes(before, after, host="cible-poste", now_ms=1000)
        self.assertEqual(len(events), 1)
        self.assertEqual(events[0].type, "new_process")
        self.assertEqual(events[0].data["pid"], 4242)
        self.assertEqual(events[0].data["exe"], "/bin/nc")
        self.assertEqual(events[0].timestamp_ms, 1000)

    def test_no_new_process_yields_no_event(self):
        snap = {1: {"ppid": 0, "user": "root", "exe": "/sbin/init", "cmdline": "init"}}
        self.assertEqual(diff_processes(snap, snap, host="h", now_ms=1), [])


class TestParseProcNetTcp(unittest.TestCase):
    # local 10.10.0.2:43210 -> remote 10.10.0.66:4444, ESTABLISHED (01), inode 54321
    ESTABLISHED = (
        "   0: 02000A0A:A8CA 42000A0A:115C 01 00000000:00000000 "
        "00:00000000 00000000  1000        0 54321 1 0000000000000000 ..."
    )
    # listening socket 0.0.0.0:22, state LISTEN (0A) -> must be ignored (not outbound)
    LISTEN = (
        "   1: 00000000:0016 00000000:0000 0A 00000000:00000000 "
        "00:00000000 00000000     0        0 111 1 0000000000000000 ..."
    )
    # a short connection that already closed: remote 10.10.0.66:8080, TIME_WAIT (06)
    TIME_WAIT = (
        "   2: 02000A0A:A8CB 42000A0A:1F90 06 00000000:00000000 "
        "00:00000000 00000000  1000        0 0 1 0000000000000000 ..."
    )
    HEADER = (
        "  sl  local_address rem_address   st tx_queue rx_queue tr tm->when "
        "retrnsmt   uid  timeout inode"
    )

    def test_parses_established_connection_endpoints(self):
        conns = parse_proc_net_tcp("\n".join([self.HEADER, self.ESTABLISHED]))
        self.assertEqual(len(conns), 1)
        conn = conns[0]
        self.assertEqual(conn.local_ip, "10.10.0.2")
        self.assertEqual(conn.rem_ip, "10.10.0.66")
        self.assertEqual(conn.rem_port, 4444)
        self.assertEqual(conn.state, "01")
        self.assertEqual(conn.inode, 54321)

    def test_outbound_events_keep_established_and_drop_listeners(self):
        conns = parse_proc_net_tcp("\n".join([self.HEADER, self.ESTABLISHED, self.LISTEN]))
        events = outbound_events(conns, host="cible-poste", now_ms=2000)
        self.assertEqual(len(events), 1)
        event = events[0]
        self.assertEqual(event.type, "outbound_conn")
        self.assertEqual(event.data["dest_ip"], "10.10.0.66")
        self.assertEqual(event.data["dest_port"], 4444)
        self.assertEqual(event.data["proto"], "tcp")
        self.assertEqual(event.timestamp_ms, 2000)

    def test_outbound_events_capture_recently_closed_short_connections(self):
        # A beacon/download can open and close between two polls; it lingers in
        # TIME_WAIT long enough to still be captured, so it is not missed.
        conns = parse_proc_net_tcp("\n".join([self.HEADER, self.TIME_WAIT]))
        events = outbound_events(conns, host="cible-poste", now_ms=3000)
        self.assertEqual(len(events), 1)
        self.assertEqual(events[0].data["dest_ip"], "10.10.0.66")
        self.assertEqual(events[0].data["dest_port"], 8080)

    def test_outbound_events_resolve_pid_and_proc_when_possible(self):
        conns = parse_proc_net_tcp("\n".join([self.HEADER, self.ESTABLISHED]))
        events = outbound_events(
            conns,
            host="cible-poste",
            now_ms=2000,
            resolve={54321: (4242, "nc")},
        )
        self.assertEqual(events[0].data["pid"], 4242)
        self.assertEqual(events[0].data["proc"], "nc")


class TestExecEventFromDatagram(unittest.TestCase):
    """The exec hook (bank/poste_default/exec_hook.c, LD_PRELOAD) sends one
    NUL-separated datagram per exec: pid, ppid, uid, exe, cmdline. The polling
    agent misses most short-lived commands (lab/bank/poste_default/README.md);
    this is how it still sees them, as soon as they start.
    """

    def datagram(self, pid=4242, ppid=1, uid=1000, exe="/usr/bin/uname", cmdline="uname -a"):
        return "\0".join(["exec", str(pid), str(ppid), str(uid), exe, cmdline]).encode()

    def test_parses_a_well_formed_datagram(self):
        event = exec_event_from_datagram(
            self.datagram(),
            host="cible-poste",
            now_ms=1000,
            self_pid=1,
            user_lookup=lambda uid: "victime",
        )
        self.assertIsNotNone(event)
        self.assertEqual(event.type, "new_process")
        self.assertEqual(event.data["pid"], 4242)
        self.assertEqual(event.data["ppid"], 1)
        self.assertEqual(event.data["user"], "victime")
        self.assertEqual(event.data["exe"], "/usr/bin/uname")
        self.assertEqual(event.data["cmdline"], "uname -a")
        self.assertEqual(event.timestamp_ms, 1000)

    def test_ignores_the_agents_own_exec(self):
        event = exec_event_from_datagram(
            self.datagram(pid=1),
            host="cible-poste",
            now_ms=1000,
            self_pid=1,
            user_lookup=lambda uid: "root",
        )
        self.assertIsNone(event)

    def test_rejects_a_datagram_with_too_few_fields(self):
        event = exec_event_from_datagram(
            b"4242\x00/usr/bin/uname",
            host="cible-poste",
            now_ms=1000,
            self_pid=1,
            user_lookup=lambda uid: "victime",
        )
        self.assertIsNone(event)

    def test_rejects_a_non_numeric_pid(self):
        event = exec_event_from_datagram(
            b"exec\x00not-a-pid\x001\x001000\x00/bin/sh\x00sh",
            host="cible-poste",
            now_ms=1000,
            self_pid=1,
            user_lookup=lambda uid: "victime",
        )
        self.assertIsNone(event)

    def test_falls_back_to_the_uid_when_lookup_fails(self):
        def failing_lookup(uid):
            raise KeyError(uid)

        event = exec_event_from_datagram(
            self.datagram(uid=1234),
            host="cible-poste",
            now_ms=1000,
            self_pid=1,
            user_lookup=failing_lookup,
        )
        self.assertEqual(event.data["user"], "1234")

    def test_rejects_a_datagram_with_the_wrong_type_tag(self):
        event = exec_event_from_datagram(
            b"conn\x004242\x00nc\x00172.18.0.3\x004444\x00tcp",
            host="cible-poste",
            now_ms=1000,
            self_pid=1,
            user_lookup=lambda uid: "victime",
        )
        self.assertIsNone(event)


class TestConnEventFromDatagram(unittest.TestCase):
    """The connect() wrapper (exec_hook.c) sends one datagram per connect()
    call: reporting the attempt immediately means a refused or very
    short-lived connection is seen too (a lateral-movement SSH probe nothing
    answers, a sub-second C2 beacon) — polling /proc/net/tcp afterwards can
    miss both (contracts/lab.md).
    """

    def datagram(self, pid=4242, proc="nc", dest_ip="172.18.0.3", dest_port=4444, proto="tcp"):
        return "\0".join(["conn", str(pid), proc, dest_ip, str(dest_port), proto]).encode()

    def test_parses_a_well_formed_datagram(self):
        event = conn_event_from_datagram(self.datagram(), host="cible-poste", now_ms=2000)
        self.assertIsNotNone(event)
        self.assertEqual(event.type, "outbound_conn")
        self.assertEqual(event.data["pid"], 4242)
        self.assertEqual(event.data["proc"], "nc")
        self.assertEqual(event.data["dest_ip"], "172.18.0.3")
        self.assertEqual(event.data["dest_port"], 4444)
        self.assertEqual(event.data["proto"], "tcp")
        self.assertEqual(event.timestamp_ms, 2000)

    def test_rejects_a_datagram_with_the_wrong_type_tag(self):
        event = conn_event_from_datagram(
            b"exec\x004242\x001\x001000\x00/usr/bin/uname\x00uname -a",
            host="cible-poste",
            now_ms=2000,
        )
        self.assertIsNone(event)

    def test_rejects_a_datagram_with_too_few_fields(self):
        event = conn_event_from_datagram(
            b"conn\x004242\x00nc", host="cible-poste", now_ms=2000
        )
        self.assertIsNone(event)

    def test_rejects_a_non_numeric_port(self):
        event = conn_event_from_datagram(
            b"conn\x004242\x00nc\x00172.18.0.3\x00not-a-port\x00tcp",
            host="cible-poste",
            now_ms=2000,
        )
        self.assertIsNone(event)


class TestMergeExecIntoSnapshot(unittest.TestCase):
    def test_adds_the_hooked_pid_so_the_next_poll_does_not_report_it_again(self):
        previous = {1: {"ppid": 0, "user": "root", "exe": "/sbin/init", "cmdline": "init"}}
        info = {"ppid": 1, "user": "victime", "exe": "/usr/bin/uname", "cmdline": "uname -a"}

        merged = merge_exec_into_snapshot(previous, 4242, info)

        self.assertIn(4242, merged)
        self.assertEqual(merged[4242], info)
        # The original snapshot is untouched (pure function).
        self.assertNotIn(4242, previous)

    def test_a_later_poll_of_the_same_pid_no_longer_looks_new(self):
        previous = {}
        info = {"ppid": 1, "user": "victime", "exe": "/bin/sh", "cmdline": "sh -c id"}
        merged = merge_exec_into_snapshot(previous, 4242, info)

        after = {4242: info}
        self.assertEqual(diff_processes(merged, after, host="cible-poste", now_ms=2000), [])


if __name__ == "__main__":
    unittest.main()
