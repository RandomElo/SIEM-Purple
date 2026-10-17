"""Integration test for the machine_cli used by deploy.sh."""

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

CLI = Path(__file__).resolve().parents[2] / "bin" / "machine_cli.py"


def _write_ssh_machine(bank: Path):
    machine_dir = bank / "ssh_weak_password"
    machine_dir.mkdir(parents=True)
    (machine_dir / "machine.json").write_text(
        json.dumps(
            {
                "name": "ssh_weak_password",
                "service": "cible-ssh",
                "description": "x",
                "telemetry": ["/var/log/lab/ssh/auth.log"],
                "misconfigurations": [],
                "credentials": [],
                "listens": [],
            }
        ),
        encoding="utf-8",
    )
    (machine_dir / "Dockerfile").write_text("FROM scratch\n", encoding="utf-8")


def _write_web_image_machine(bank: Path):
    machine_dir = bank / "web_juice_shop"
    machine_dir.mkdir(parents=True)
    (machine_dir / "machine.json").write_text(
        json.dumps(
            {
                "name": "web_juice_shop",
                "service": "cible-web",
                "image": "bkimminich/juice-shop",
                "description": "x",
                "telemetry": ["/var/log/lab/web/access.log"],
                "misconfigurations": [],
                "credentials": [],
                "listens": [{"port": 3000, "proto": "tcp"}],
            }
        ),
        encoding="utf-8",
    )


def _run(args):
    return subprocess.run(
        [sys.executable, str(CLI), *args], capture_output=True, text=True
    )


class TestMachineCliResolve(unittest.TestCase):
    def test_resolve_prints_shell_assignments(self):
        with tempfile.TemporaryDirectory() as tmp:
            bank = Path(tmp) / "bank"
            _write_ssh_machine(bank)
            result = _run(["resolve", "ssh_weak_password", "--bank", str(bank)])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("MACHINE_SERVICE=cible-ssh", result.stdout)
            self.assertIn("MACHINE_NAME=ssh_weak_password", result.stdout)
            self.assertIn("ssh_weak_password", result.stdout)  # context path

    def test_resolve_emits_image_and_its_upstream_port(self):
        with tempfile.TemporaryDirectory() as tmp:
            bank = Path(tmp) / "bank"
            _write_web_image_machine(bank)
            result = _run(["resolve", "web_juice_shop", "--bank", str(bank)])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("MACHINE_IMAGE=bkimminich/juice-shop", result.stdout)
            self.assertIn("MACHINE_PORT=3000", result.stdout)

    def test_resolve_emits_companion_db_and_env(self):
        with tempfile.TemporaryDirectory() as tmp:
            bank = Path(tmp) / "bank"
            md = bank / "web_dvna"
            md.mkdir(parents=True)
            (md / "machine.json").write_text(
                json.dumps(
                    {
                        "name": "web_dvna",
                        "service": "cible-web",
                        "image": "appsecco/dvna",
                        "description": "x",
                        "telemetry": ["/var/log/lab/web/access.log"],
                        "listens": [{"port": 9090, "proto": "tcp"}],
                        "env": {"MYSQL_HOST": "cible-web-db"},
                        "database": {"image": "mysql:5.7", "env": {"MYSQL_DATABASE": "dvna"}},
                    }
                ),
                encoding="utf-8",
            )
            result = _run(["resolve", "web_dvna", "--bank", str(bank)])
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("MACHINE_DB_IMAGE=mysql:5.7", result.stdout)
            self.assertIn("MYSQL_DATABASE=dvna", result.stdout)
            self.assertIn("MYSQL_HOST=cible-web-db", result.stdout)

    def test_resolve_unknown_machine_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            bank = Path(tmp) / "bank"
            _write_ssh_machine(bank)
            result = _run(["resolve", "nope", "--bank", str(bank)])
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("ssh_weak_password", result.stderr)  # lists available


if __name__ == "__main__":
    unittest.main()
