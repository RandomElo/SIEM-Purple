"""Tests for the lab's shell scripts, run against shimmed commands."""

import unittest

from tests.shimlib import LAB_DIR, ShimEnv

ATTACKS = LAB_DIR / "attacker" / "attacks"


class TestEnsureShared(unittest.TestCase):
    def test_creates_network_and_volume_when_missing(self):
        with ShimEnv(inspect_rc=1) as sh:
            r = sh.run("./ensure_shared.sh")
            self.assertEqual(r.returncode, 0, r.stderr)
            calls = sh.calls()
            self.assertIn("network create --internal siem-purple-lab", calls)
            self.assertIn("volume create siem-purple-lab-logs", calls)

    def test_skips_creation_when_already_present(self):
        with ShimEnv(inspect_rc=0) as sh:
            sh.run("./ensure_shared.sh")
            calls = sh.calls()
            self.assertNotIn("network create", calls)
            self.assertNotIn("volume create", calls)


class TestDeploy(unittest.TestCase):
    def test_image_machine_is_run_with_its_image_and_alias(self):
        with ShimEnv() as sh:
            r = sh.run("./deploy.sh", "web_dvwa")
            self.assertEqual(r.returncode, 0, r.stderr)
            calls = sh.calls()
            self.assertIn("vulnerables/web-dvwa", calls)
            self.assertIn("--network-alias cible-web", calls)

    def test_build_machine_goes_through_compose(self):
        with ShimEnv() as sh:
            r = sh.run("./deploy.sh", "ssh_weak_password")
            self.assertEqual(r.returncode, 0, r.stderr)
            self.assertIn("compose up -d --build cible-ssh", sh.calls())

    def test_unknown_machine_fails(self):
        with ShimEnv() as sh:
            r = sh.run("./deploy.sh", "does_not_exist")
            self.assertNotEqual(r.returncode, 0)


class TestSshPayloads(unittest.TestCase):
    def test_bruteforce_makes_one_attempt_per_iteration(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "ssh_bruteforce.sh"), "cible-ssh", "22", "admin", "5")
            self.assertEqual(sh.calls().count("sshpass"), 5)

    def test_user_enum_probes_several_usernames(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "ssh_user_enum.sh"), "cible-ssh", "22")
            calls = sh.calls()
            self.assertIn("root@cible-ssh", calls)
            self.assertIn("admin@cible-ssh", calls)


class TestScanPayloads(unittest.TestCase):
    def test_port_scan_passes_the_range(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "port_scan.sh"), "cible-ssh", "1-100")
            calls = sh.calls()
            self.assertIn("nmap", calls)
            self.assertIn("1-100", calls)

    def test_service_version_scan_uses_sv(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "service_version_scan.sh"), "cible-ssh")
            self.assertIn("-sV", sh.calls())


class TestWebPayloads(unittest.TestCase):
    def test_web_scan_requests_known_sensitive_paths(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "web_scan.sh"), "cible-web")
            calls = sh.calls()
            self.assertIn("/.git/config", calls)
            self.assertIn("/robots.txt", calls)

    def test_http_probe_sqli_login_sends_an_injection(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "http_probe.sh"), "cible-web", "sqli_login")
            calls = sh.calls()
            self.assertIn("/login", calls)
            self.assertIn("admin'", calls)

    def test_http_probe_lfi_targets_passwd(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "http_probe.sh"), "cible-web", "lfi")
            self.assertIn("/etc/passwd", sh.calls())

    def test_http_probe_cmd_injection_injects_a_command(self):
        with ShimEnv() as sh:
            sh.run(str(ATTACKS / "http_probe.sh"), "cible-web", "cmd_injection")
            self.assertIn("ping", sh.calls())

    def test_http_probe_unknown_mode_fails(self):
        with ShimEnv() as sh:
            r = sh.run(str(ATTACKS / "http_probe.sh"), "cible-web", "bogus_mode")
            self.assertNotEqual(r.returncode, 0)


if __name__ == "__main__":
    unittest.main()
