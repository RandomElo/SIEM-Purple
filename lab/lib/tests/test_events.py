"""Tests for the shared events-log writer (lab/control/events.jsonl format),
used by the control panel for its own actions and by run_chain.py (a separate
process) to report live step-by-step progress.
"""

import json
import tempfile
import unittest
from pathlib import Path

from lib.events import append_event, read_events


class TestAppendEvent(unittest.TestCase):
    def test_writes_one_json_line_with_the_given_fields(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "events.jsonl"
            append_event(path, "chain", "full_breach", ok=True, message="chaîne lancée", clock=lambda: 1000)

            lines = path.read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), 1)
            event = json.loads(lines[0])
            self.assertEqual(event["ts_ms"], 1000)
            self.assertEqual(event["kind"], "chain")
            self.assertEqual(event["name"], "full_breach")
            self.assertTrue(event["ok"])
            self.assertEqual(event["message"], "chaîne lancée")

    def test_creates_the_parent_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "nested" / "events.jsonl"
            append_event(path, "attack", "port_scan", clock=lambda: 1)
            self.assertTrue(path.exists())

    def test_extra_fields_are_merged_into_the_event(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "events.jsonl"
            append_event(
                path,
                "chain_step",
                "full_breach",
                message="port_scan (1/15)",
                extra={"step": "port_scan", "index": 1, "total": 15},
                clock=lambda: 1,
            )
            event = json.loads(path.read_text(encoding="utf-8").splitlines()[0])
            self.assertEqual(event["step"], "port_scan")
            self.assertEqual(event["index"], 1)
            self.assertEqual(event["total"], 15)

    def test_appends_without_overwriting_earlier_lines(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "events.jsonl"
            append_event(path, "attack", "a", clock=lambda: 1)
            append_event(path, "attack", "b", clock=lambda: 2)
            self.assertEqual(len(path.read_text(encoding="utf-8").splitlines()), 2)


class TestReadEvents(unittest.TestCase):
    def test_returns_an_empty_list_when_the_file_is_missing(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(read_events(Path(tmp) / "missing.jsonl"), [])

    def test_returns_newest_first_up_to_the_limit(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "events.jsonl"
            for i in range(5):
                append_event(path, "attack", f"a{i}", clock=lambda i=i: i)
            events = read_events(path, limit=3)
            self.assertEqual([e["name"] for e in events], ["a4", "a3", "a2"])

    def test_skips_unparsable_lines_instead_of_raising(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "events.jsonl"
            append_event(path, "attack", "ok_one", clock=lambda: 1)
            with path.open("a", encoding="utf-8") as handle:
                handle.write("not json\n")
            events = read_events(path)
            self.assertEqual(len(events), 1)


if __name__ == "__main__":
    unittest.main()
