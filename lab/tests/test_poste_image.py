"""Static checks that the poste image wires in the exec hook (exec_hook.c)
via /etc/ld.so.preload. Real behavior (a hooked command actually reaching
agent.jsonl) is for the integration test; building the image here would be
slow for every test run.
"""

import unittest

from tests.shimlib import LAB_DIR

DOCKERFILE = LAB_DIR / "bank" / "poste_default" / "Dockerfile"


class TestPosteImage(unittest.TestCase):
    def test_compiles_the_exec_hook_in_its_own_stage(self):
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("AS hook", dockerfile)
        self.assertIn("gcc", dockerfile)
        self.assertIn("-shared", dockerfile)
        self.assertIn("-fPIC", dockerfile)
        self.assertIn("exec_hook.c", dockerfile)

    def test_final_image_only_copies_the_compiled_hook_no_compiler(self):
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        # The final (unnamed) stage installs its own packages separately from
        # the "hook" stage's gcc/libc6-dev: it must not repeat them.
        final_stage = dockerfile.rsplit("\nFROM debian:12-slim\n", 1)[-1]
        self.assertNotIn("gcc", final_stage)
        self.assertIn("COPY --from=hook", final_stage)

    def test_registers_the_hook_in_ld_so_preload(self):
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("/etc/ld.so.preload", dockerfile)
        self.assertIn("libposte_exec.so", dockerfile)

    def test_installs_the_tools_network_discovery_calls(self):
        # postex/network_discovery.sh runs `ip` and `ss`; without iproute2
        # both fail as "command not found" before any exec happens, so even
        # the exec hook never sees them (bash never calls execve() for a
        # missing binary).
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("iproute2", dockerfile)

    def test_installs_ssh_for_lateral_movement(self):
        # postex/lateral_movement.sh calls `ssh` (its stderr is redirected to
        # /dev/null, so "command not found" was silent): without
        # openssh-client it never execs at all, hook or no hook.
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("openssh-client", dockerfile)


if __name__ == "__main__":
    unittest.main()
