"""End-to-end tests of the control actions: they run the REAL scripts (with
Docker shimmed), so a missing wrapper or a broken command path is caught here,
unlike the unit tests that inject a fake runner.
"""

import json
import os
import tempfile
import unittest
from pathlib import Path

from control.actions import LabActions
from tests.shimlib import ShimEnv


class _ShimEnviron:
    """Temporarily put the shim PATH (and friends) into os.environ, since
    LabActions runs subprocesses with the ambient environment."""

    def __init__(self, shim: ShimEnv, runs_dir: str):
        self.extra = dict(shim.env)
        self.extra["LAB_RUNS_DIR"] = runs_dir

    def __enter__(self):
        self._saved = os.environ.copy()
        os.environ.update(self.extra)
        return self

    def __exit__(self, *exc):
        os.environ.clear()
        os.environ.update(self._saved)


class TestActionsRunRealScripts(unittest.TestCase):
    def test_every_web_and_ssh_scenario_runs_and_writes_ground_truth(self):
        # A representative scenario from each family; web_scan is the one the
        # user hit (no scenarios/web_scan.sh wrapper existed).
        for name in ("web_scan", "sqli_login", "ssh_bruteforce", "port_scan"):
            with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
                with _ShimEnviron(sh, runs):
                    result = LabActions().run_scenario(name)
                self.assertEqual(result["scenario"], name)
                files = list(Path(runs).rglob("ground-truth.jsonl"))
                self.assertEqual(len(files), 1, f"{name}: ground truth not written")
                record = json.loads(files[0].read_text(encoding="utf-8").splitlines()[0])
                self.assertEqual(record["technique"], name)

    def test_deploy_runs_the_real_deploy_script(self):
        with ShimEnv() as sh, tempfile.TemporaryDirectory() as runs:
            with _ShimEnviron(sh, runs):
                result = LabActions().deploy("web_dvwa")
            self.assertEqual(result["machine"], "web_dvwa")
            self.assertIn("vulnerables/web-dvwa", sh.calls())


if __name__ == "__main__":
    unittest.main()
