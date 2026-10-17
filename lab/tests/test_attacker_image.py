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
    "gobuster": "gobuster",
}
# Packages that are support libraries or runtimes, not a command a payload calls
# directly. python3 runs the C2 sink that post-exploitation payloads connect to.
SUPPORT = {"ca-certificates", "python3"}

SINK = LAB_DIR / "attacker" / "sink.py"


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

    def test_attacker_runs_the_c2_sink_listening_on_the_postex_ports(self):
        dockerfile = DOCKERFILE.read_text(encoding="utf-8")
        self.assertIn("python3", _installed_packages())
        self.assertTrue(SINK.is_file(), "attacker/sink.py is missing")
        self.assertIn("sink.py", dockerfile, "the Dockerfile CMD must run the sink")
        # The sink must listen on the ports the poste payloads call back on.
        sink = SINK.read_text(encoding="utf-8")
        for port in ("4444", "8080", "9001"):
            self.assertIn(port, sink, f"sink does not listen on {port}")

    def test_every_tool_used_by_a_payload_is_installed(self):
        installed = _installed_packages()
        payloads = _all_payloads()
        for package, command in PACKAGE_COMMANDS.items():
            if re.search(rf"\b{re.escape(command)}\b", payloads):
                self.assertIn(
                    package, installed, f"{command} utilisé mais {package} non installé"
                )


WORDLISTS = LAB_DIR / "attacker" / "wordlists"


def _entries(name: str) -> list[str]:
    text = (WORDLISTS / name).read_text(encoding="utf-8")
    return [line.strip() for line in text.splitlines() if line.strip()]


class TestWordlists(unittest.TestCase):
    """The scans and brute forces must be real: substantial wordlists, not a
    handful of tokens. A dense burst is what makes the telemetry worth detecting.
    """

    def test_dir_enum_wordlist_is_a_real_content_discovery_list(self):
        paths = _entries("common.txt")
        self.assertGreaterEqual(len(paths), 150, "liste de chemins trop courte")
        for expected in ("admin", "backup", "config.php", "api"):
            self.assertIn(expected, paths)

    def test_password_wordlist_is_a_real_brute_force_list(self):
        passwords = _entries("passwords.txt")
        self.assertGreaterEqual(len(passwords), 40, "liste de mots de passe trop courte")
        for expected in ("password", "123456", "admin"):
            self.assertIn(expected, passwords)


if __name__ == "__main__":
    unittest.main()
