"""End-to-end test of run_scenario.py: with Docker shimmed, running a scenario
brings up the attacker, launches the payload and writes a valid ground-truth
line (format: contracts/ground-truth.md)."""

import json
import sys
import tempfile
import unittest
from pathlib import Path

from tests.shimlib import LAB_DIR, ShimEnv


class TestRunScenarioEndToEnd(unittest.TestCase):
    def test_ssh_bruteforce_writes_one_ground_truth_line(self):
        with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
            sh.env["LAB_RUNS_DIR"] = runs
            r = sh.run(sys.executable, str(LAB_DIR / "bin" / "run_scenario.py"), "ssh_bruteforce")
            self.assertEqual(r.returncode, 0, r.stderr)

            files = list(Path(runs).rglob("ground-truth.jsonl"))
            self.assertEqual(len(files), 1, "exactly one ground-truth file")
            lines = files[0].read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), 1)
            record = json.loads(lines[0])
            self.assertEqual(record["technique"], "ssh_bruteforce")
            self.assertEqual(record["attacker"], "10.10.0.99")  # from the docker shim
            self.assertEqual(record["expected_type"], "auth_fail")
            self.assertLessEqual(record["start_ms"], record["end_ms"])

    def test_the_attacker_is_brought_up_and_the_payload_launched(self):
        with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
            sh.env["LAB_RUNS_DIR"] = runs
            sh.run(sys.executable, str(LAB_DIR / "bin" / "run_scenario.py"), "port_scan")
            calls = sh.calls()
            self.assertIn("compose up -d attaquant", calls)
            self.assertIn("port_scan.sh", calls)

    def test_post_exploitation_scenario_runs_on_the_poste(self):
        with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
            sh.env["LAB_RUNS_DIR"] = runs
            r = sh.run(sys.executable, str(LAB_DIR / "bin" / "run_scenario.py"), "reverse_shell")
            self.assertEqual(r.returncode, 0, r.stderr)
            calls = sh.calls()
            # The poste is brought up and the payload is launched inside it,
            # while the attacker box (the connect-back target) is up too.
            self.assertIn("compose up -d cible-poste", calls)
            self.assertIn("compose up -d attaquant", calls)
            self.assertIn("exec -T cible-poste /opt/postex/reverse_shell.sh", calls)

            record = json.loads(next(Path(runs).rglob("ground-truth.jsonl")).read_text().splitlines()[0])
            self.assertEqual(record["technique"], "reverse_shell")
            self.assertEqual(record["expected_type"], "outbound_conn")
            self.assertEqual(record["target"], "cible-poste")

    def test_unknown_scenario_fails_without_touching_docker(self):
        with ShimEnv() as sh:
            r = sh.run(sys.executable, str(LAB_DIR / "bin" / "run_scenario.py"), "nope")
            self.assertNotEqual(r.returncode, 0)
            self.assertNotIn("compose up", sh.calls())


if __name__ == "__main__":
    unittest.main()
