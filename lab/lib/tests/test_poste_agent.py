"""Tests of lib/poste_agent.py: the pure logic of the poste host agent.

The agent watches /proc for new processes and outbound connections and writes
host telemetry (lib/host_telemetry). Here we test the pure functions: the
snapshot diff and the /proc/net/tcp parsing. Reading /proc and the polling loop
are the thin untested shell, checked by the real integration test.
"""

import unittest

from lib.poste_agent import diff_processes, outbound_events, parse_proc_net_tcp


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


if __name__ == "__main__":
    unittest.main()
