"""Tests for the bank of (deliberately) misconfigured target machines."""

import json
import tempfile
import unittest
from pathlib import Path

from lib.machine_bank import Machine, get_machine, load_bank, load_machine

REAL_BANK = Path(__file__).resolve().parents[2] / "bank"


def _write_machine(root: Path, name: str, with_dockerfile: bool = True, **overrides):
    manifest = dict(
        name=name,
        service="cible-ssh",
        description="test target",
        summary="a weak SSH box",
        source="SIEM-Purple",
        category="ssh",
        severity="high",
        telemetry=["/var/log/lab/ssh/auth.log"],
        telemetry_ready=True,
        tags=["Weak creds", "No throttle"],
        vulnerabilities=[{"name": "weak password", "explains": "guessable creds"}],
        attacks=["ssh_bruteforce"],
        misconfigurations=["weak password"],
        credentials=[{"user": "admin", "password": "admin123", "note": "test only"}],
        listens=[{"port": 22, "proto": "tcp"}],
    )
    manifest.update(overrides)
    machine_dir = root / name
    machine_dir.mkdir(parents=True)
    (machine_dir / "machine.json").write_text(json.dumps(manifest), encoding="utf-8")
    if with_dockerfile:
        (machine_dir / "Dockerfile").write_text("FROM scratch\n", encoding="utf-8")
    return machine_dir / "machine.json"


class TestLoadMachine(unittest.TestCase):
    def test_loads_a_valid_manifest_with_its_card_fields(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(Path(tmp), "ssh_weak_password")
            machine = load_machine(path)
            self.assertIsInstance(machine, Machine)
            self.assertEqual(machine.name, "ssh_weak_password")
            self.assertEqual(machine.service, "cible-ssh")
            self.assertEqual(machine.summary, "a weak SSH box")
            self.assertEqual(machine.severity, "high")
            self.assertEqual(machine.attacks, ("ssh_bruteforce",))
            self.assertEqual(machine.tags, ("Weak creds", "No throttle"))
            self.assertEqual(machine.vulnerabilities[0]["name"], "weak password")
            self.assertTrue(machine.telemetry_ready)
            self.assertIsNone(machine.image)

    def test_loads_a_machine_backed_by_an_existing_image(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(
                Path(tmp),
                "web_dvwa",
                with_dockerfile=False,
                service="cible-web",
                image="vulnerables/web-dvwa",
                telemetry=["/var/log/lab/web/access.log"],
            )
            machine = load_machine(path)
            self.assertEqual(machine.image, "vulnerables/web-dvwa")

    def test_loads_image_env_and_companion_database(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(
                Path(tmp),
                "web_dvna",
                with_dockerfile=False,
                service="cible-web",
                image="appsecco/dvna",
                telemetry=["/var/log/lab/web/access.log"],
                env={"MYSQL_HOST": "cible-web-db", "MYSQL_USER": "dvna"},
                database={"image": "mysql:5.7", "env": {"MYSQL_DATABASE": "dvna"}},
            )
            machine = load_machine(path)
            self.assertEqual(machine.env["MYSQL_HOST"], "cible-web-db")
            self.assertEqual(machine.database["image"], "mysql:5.7")

    def test_env_and_database_default_to_empty(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(Path(tmp), "ssh_weak_password")
            machine = load_machine(path)
            self.assertEqual(machine.env, {})
            self.assertIsNone(machine.database)

    def test_rejects_machine_with_neither_image_nor_dockerfile(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(Path(tmp), "bad", with_dockerfile=False)
            with self.assertRaises(ValueError):
                load_machine(path)

    def test_rejects_unknown_service(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(Path(tmp), "bad", service="cible-mainframe")
            with self.assertRaises(ValueError):
                load_machine(path)

    def test_rejects_missing_telemetry(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = _write_machine(Path(tmp), "bad", telemetry=[])
            with self.assertRaises(ValueError):
                load_machine(path)


class TestLoadBank(unittest.TestCase):
    def test_loads_every_machine_keyed_by_name(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _write_machine(root, "ssh_weak_password")
            _write_machine(root, "web_dir_listing", service="cible-web")
            bank = load_bank(root)
            self.assertEqual(set(bank), {"ssh_weak_password", "web_dir_listing"})

    def test_get_machine_raises_with_available_names_listed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            _write_machine(root, "ssh_weak_password")
            bank = load_bank(root)
            with self.assertRaises(ValueError) as caught:
                get_machine(bank, "does_not_exist")
            self.assertIn("ssh_weak_password", str(caught.exception))


class TestShippedBank(unittest.TestCase):
    def test_the_bank_in_the_repo_is_valid_and_not_empty(self):
        bank = load_bank(REAL_BANK)
        self.assertTrue(bank, "the shipped bank should not be empty")
        self.assertIn("ssh_weak_password", bank)

    def test_the_bank_offers_about_ten_machines(self):
        bank = load_bank(REAL_BANK)
        self.assertGreaterEqual(len(bank), 10)

    def test_every_listed_attack_is_a_known_scenario(self):
        from lib.scenario import SCENARIOS

        bank = load_bank(REAL_BANK)
        for machine in bank.values():
            for attack in machine.attacks:
                self.assertIn(attack, SCENARIOS, f"{machine.name}: {attack}")


if __name__ == "__main__":
    unittest.main()
