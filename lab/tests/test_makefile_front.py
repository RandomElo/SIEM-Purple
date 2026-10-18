"""Static check that the shared Makefile runs the frontend checks in Docker."""

import unittest

from tests.shimlib import LAB_DIR

MAKEFILE = LAB_DIR.parent / "Makefile"


def recipe(text: str, target: str) -> str:
    return text.split(f"\n{target}:", 1)[1].split("\n\n", 1)[0]


class TestMakefileFrontTargets(unittest.TestCase):
    def setUp(self):
        self.text = MAKEFILE.read_text(encoding="utf-8")

    def test_front_targets_exist_and_are_phony(self):
        phony = " ".join(line for line in self.text.splitlines() if line.startswith(".PHONY:"))
        for target in ("front-test", "front-lint"):
            self.assertRegex(self.text, rf"(?m)^{target}:", f"no {target} target")
            self.assertIn(target, phony, f"{target} not in .PHONY")

    def test_front_test_runs_vitest_in_a_node_container(self):
        target = recipe(self.text, "front-test")
        # The container is shared by both targets through the NODE variable.
        self.assertIn("$(NODE)", target)
        self.assertRegex(self.text, r"(?m)^NODE := docker run .*\\\n.*node:22-alpine")
        self.assertIn("npm ci", target)
        self.assertIn("npm test", target)

    def test_front_lint_runs_eslint_and_the_typescript_build(self):
        target = recipe(self.text, "front-lint")
        self.assertIn("npm run lint", target)
        self.assertIn("npm run build", target)


if __name__ == "__main__":
    unittest.main()
