"""Static check of the workaround for ASan crashes on recent kernels.

GCC 12's AddressSanitizer crashes at random (endless DEADLYSIGNAL, no stack)
when the kernel uses vm.mmap_rnd_bits=32. `make test` therefore runs ctest
under `setarch -R` (no address randomization for the tests only), which needs
the personality() syscall that Docker's default seccomp profile blocks.
"""

import re
import unittest

from tests.shimlib import LAB_DIR

ROOT = LAB_DIR.parent


def block(text: str, header: str) -> str:
    match = re.search(rf"(?ms)^{re.escape(header)}\n(.*?)(?=^\S|^  \S|\Z)", text)
    if match is None:
        raise AssertionError(f"{header!r} not found")
    return match.group(1)


class TestAsanAslrWorkaround(unittest.TestCase):
    def test_make_test_runs_ctest_without_address_randomization(self):
        makefile = (ROOT / "Makefile").read_text(encoding="utf-8")
        recipe = makefile.split("\ntest:", 1)[1].split("\n\n", 1)[0]
        self.assertIn("setarch -R ctest", recipe)

    def test_dev_service_allows_the_personality_syscall(self):
        compose = (ROOT / "docker-compose.yml").read_text(encoding="utf-8")
        dev = block(compose, "  dev:")
        self.assertIn("seccomp=unconfined", dev)


if __name__ == "__main__":
    unittest.main()
