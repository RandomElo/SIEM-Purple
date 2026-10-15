"""Static checks on the attacker image: the apt packages it installs must line
up with the tools the payloads actually call. Catches a package that does not
exist or is unused (e.g. nikto) and a tool used but not installed, without
building the image.
"""

import re
import unittest

from tests.shimlib import LAB_DIR

DOCKERFILE = LAB_DIR / "attacker" / "Dockerfile"
ATTACKS = LAB_DIR / "attacker" / "attacks"

# apt package -> the command it provides that a payload would call.
PACKAGE_COMMANDS = {
    "sshpass": "sshpass",
    "openssh-client": "ssh",
    "nmap": "nmap",
    "curl": "curl",
}
# Packages that are support libraries, not a command used directly.
SUPPORT = {"ca-certificates"}


def _installed_packages() -> set[str]:
    text = DOCKERFILE.read_text(encoding="utf-8").replace("\\\n", " ")
    match = re.search(r"apt-get install([^\n]*)", text)
    assert match, "no apt-get install line in the attacker Dockerfile"
    tokens = match.group(1).split()
    skip = {"-y", "--no-install-recommends", "&&", "rm", "-rf", "/var/lib/apt/lists/*"}
    return {t for t in tokens if not t.startswith("-") and t not in skip}


def _all_payloads() -> str:
    return "\n".join(p.read_text(encoding="utf-8") for p in ATTACKS.glob("*.sh"))


class TestAttackerImage(unittest.TestCase):
    def test_no_unknown_or_unused_package_is_installed(self):
        installed = _installed_packages()
        unexpected = installed - set(PACKAGE_COMMANDS) - SUPPORT
        self.assertEqual(
            unexpected, set(), f"paquets inconnus/inutiles installés : {unexpected}"
        )

    def test_every_installed_tool_is_actually_used_by_a_payload(self):
        installed = _installed_packages()
        payloads = _all_payloads()
        for package, command in PACKAGE_COMMANDS.items():
            if package in installed:
                self.assertIn(
                    command, payloads, f"{package} installé mais {command} jamais appelé"
                )

    def test_every_tool_used_by_a_payload_is_installed(self):
        installed = _installed_packages()
        payloads = _all_payloads()
        for package, command in PACKAGE_COMMANDS.items():
            if re.search(rf"\b{re.escape(command)}\b", payloads):
                self.assertIn(
                    package, installed, f"{command} utilisé mais {package} non installé"
                )


if __name__ == "__main__":
    unittest.main()
