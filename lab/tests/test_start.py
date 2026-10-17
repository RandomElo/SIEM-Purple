"""Tests for the start scripts, run against shimmed docker.

They end by exec'ing the control server (which blocks), so we run them under
`timeout` and check what docker was asked to start before that.
"""

import unittest

from tests.shimlib import LAB_DIR, ShimEnv

ROOT = LAB_DIR.parent


class TestStartScripts(unittest.TestCase):
    def _run_briefly(self, sh, script, cwd):
        sh.env["LAB_CONTROL_PORT"] = "8571"  # avoid clashing with a real server
        return sh.run("timeout", "2", script, cwd=cwd)

    def test_lab_start_prepares_network_and_attacker(self):
        with ShimEnv() as sh:
            self._run_briefly(sh, "./bin/start.sh", cwd=LAB_DIR)
            calls = sh.calls()
            self.assertIn("network create --internal siem-purple-lab", calls)
            self.assertIn("compose up -d --build attaquant", calls)

    def test_root_start_brings_up_siem_then_delegates_to_the_lab(self):
        with ShimEnv() as sh:
            self._run_briefly(sh, "./start.sh", cwd=ROOT)
            calls = sh.calls()
            self.assertIn("compose up -d --build siem", calls)
            self.assertIn("compose up -d --build attaquant", calls)


if __name__ == "__main__":
    unittest.main()
