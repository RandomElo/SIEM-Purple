"""Static check that the shared Makefile wires the lab tests onto the CI.

The lab's unit tests run in Docker like everything else; this checks the
`lab-test` target exists and runs them, without invoking make.
"""

import unittest

from tests.shimlib import LAB_DIR

MAKEFILE = LAB_DIR.parent / "Makefile"


class TestMakefileLabTarget(unittest.TestCase):
    def test_has_a_lab_test_target(self):
        text = MAKEFILE.read_text(encoding="utf-8")
        self.assertRegex(text, r"(?m)^lab-test:", "no lab-test target in the Makefile")

    def test_lab_test_is_declared_phony(self):
        text = MAKEFILE.read_text(encoding="utf-8")
        phony = [line for line in text.splitlines() if line.startswith(".PHONY:")]
        self.assertTrue(any("lab-test" in line for line in phony), "lab-test not in .PHONY")

    def test_lab_test_runs_the_lab_unit_tests_in_docker(self):
        # The recipe runs the lab tests through a Python container (no host install).
        text = MAKEFILE.read_text(encoding="utf-8")
        target = text.split("lab-test:", 1)[1].split("\n\n", 1)[0]
        self.assertIn("docker run", target)
        self.assertIn("unittest", target)


if __name__ == "__main__":
    unittest.main()
