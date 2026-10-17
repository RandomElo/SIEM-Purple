"""End-to-end test of run_chain.py: with Docker shimmed, running a chain brings
up the lab and writes one valid ground-truth line per step, under a single run
(format: contracts/ground-truth.md)."""

import json
import sys
import tempfile
import unittest
from pathlib import Path

from lib.chain import get_chain
from tests.shimlib import LAB_DIR, ShimEnv

RUN_CHAIN = LAB_DIR / "bin" / "run_chain.py"


class TestRunChainEndToEnd(unittest.TestCase):
    def test_web_breach_writes_one_ground_truth_line_per_step(self):
        with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
            sh.env["LAB_RUNS_DIR"] = runs
            r = sh.run(sys.executable, str(RUN_CHAIN), "web_breach")
            self.assertEqual(r.returncode, 0, r.stderr)

            files = list(Path(runs).rglob("ground-truth.jsonl"))
            self.assertEqual(len(files), 1, "a chain is one run, one file")
            lines = files[0].read_text(encoding="utf-8").splitlines()
            steps = get_chain("web_breach").steps
            self.assertEqual(len(lines), len(steps))
            techniques = [json.loads(line)["technique"] for line in lines]
            self.assertEqual(techniques, list(steps))

    def test_poste_killchain_runs_each_step_on_the_poste(self):
        with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
            sh.env["LAB_RUNS_DIR"] = runs
            r = sh.run(sys.executable, str(RUN_CHAIN), "poste_killchain")
            self.assertEqual(r.returncode, 0, r.stderr)
            calls = sh.calls()
            self.assertIn("compose up -d attaquant", calls)
            self.assertIn("compose up -d cible-poste", calls)
            self.assertIn("exec -T cible-poste /opt/postex/host_recon.sh", calls)

    def test_unknown_chain_fails_without_touching_docker(self):
        with ShimEnv() as sh:
            r = sh.run(sys.executable, str(RUN_CHAIN), "nope")
            self.assertNotEqual(r.returncode, 0)
            self.assertNotIn("compose up", sh.calls())


if __name__ == "__main__":
    unittest.main()
