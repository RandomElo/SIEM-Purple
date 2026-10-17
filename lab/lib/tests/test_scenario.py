"""Tests for the attack scenarios (the logic, not the real network calls).

A scenario knows which command to launch on the attacker box and which
ground-truth record the action should produce. ``run_scenario`` drives it with
an injected attack runner and clock, so the whole attack orchestration is
tested without Docker or a live target.
"""

import json
import tempfile
import unittest
from pathlib import Path

from lib.run_context import RunContext
from lib.scenario import SCENARIOS, get_scenario, run_scenario


class FakeAttacker:
    """Stands in for `docker compose exec attaquant ...`."""

    def __init__(self):
        self.commands = []

    def __call__(self, command):
        self.commands.append(list(command))


def _clock(*values):
    it = iter(values)
    return lambda: next(it)


class TestRegistry(unittest.TestCase):
    def test_known_scenarios_are_registered(self):
        self.assertIn("ssh_bruteforce", SCENARIOS)
        self.assertIn("port_scan", SCENARIOS)
        self.assertIn("web_scan", SCENARIOS)

    def test_registry_offers_about_twenty_attacks(self):
        self.assertGreaterEqual(len(SCENARIOS), 20)

    def test_every_scenario_has_a_one_line_description(self):
        for name, s in SCENARIOS.items():
            self.assertTrue(s.description.strip(), f"{name} has no description")

    def test_every_scenario_has_a_sane_shape(self):
        valid_types = {
            "auth_fail",
            "port_scan",
            "web_scan",
            "http_request",
            "new_process",
            "outbound_conn",
        }
        for name, s in SCENARIOS.items():
            self.assertEqual(s.name, name)
            self.assertTrue(s.technique and s.mitre and s.target)
            self.assertIn(s.expected_type, valid_types)
            self.assertIn(s.runs_on, {"attaquant", "cible-poste"})
            self.assertTrue(s.build_command(), f"{name} builds no command")

    def test_classic_scenarios_run_on_the_attacker_box_by_default(self):
        self.assertEqual(get_scenario("ssh_bruteforce").runs_on, "attaquant")
        self.assertEqual(get_scenario("web_scan").runs_on, "attaquant")

    def test_post_exploitation_scenarios_run_on_the_poste(self):
        postex = {
            name: s for name, s in SCENARIOS.items() if s.expected_type in {"new_process", "outbound_conn"}
        }
        self.assertTrue(postex, "no post-exploitation scenario registered")
        for name, s in postex.items():
            self.assertEqual(s.runs_on, "cible-poste", f"{name} should run on the poste")
            self.assertEqual(s.target.split(":")[0], "cible-poste", f"{name} should target the poste")

    def test_additional_post_exploitation_techniques_are_registered(self):
        for name in (
            "network_discovery",
            "credential_access",
            "privilege_escalation",
            "defense_evasion",
            "lateral_movement",
        ):
            s = get_scenario(name)
            self.assertEqual(s.runs_on, "cible-poste", name)
            self.assertEqual(s.target.split(":")[0], "cible-poste", name)
            self.assertIn(s.expected_type, {"new_process", "outbound_conn"}, name)
            self.assertEqual(s.build_command()[0], f"/opt/postex/{name}.sh", name)

    def test_reverse_shell_is_registered_against_the_poste(self):
        s = get_scenario("reverse_shell")
        self.assertEqual(s.expected_type, "outbound_conn")
        self.assertEqual(s.runs_on, "cible-poste")
        self.assertEqual(s.build_command()[0], "/opt/postex/reverse_shell.sh")

    def test_web_scan_targets_the_web_box(self):
        scenario = get_scenario("web_scan")
        self.assertEqual(scenario.target, "cible-web:80")
        self.assertEqual(scenario.expected_type, "web_scan")
        self.assertEqual(
            scenario.build_command(), ["/opt/attacks/web_scan.sh", "cible-web"]
        )

    def test_web_injection_passes_its_mode_to_the_probe(self):
        scenario = get_scenario("sqli_login")
        self.assertEqual(
            scenario.build_command(),
            ["/opt/attacks/http_probe.sh", "cible-web", "sqli_login"],
        )

    def test_dir_enum_runs_gobuster_against_the_web_box(self):
        scenario = get_scenario("dir_enum")
        self.assertEqual(scenario.target, "cible-web:80")
        self.assertEqual(scenario.expected_type, "web_scan")
        self.assertEqual(scenario.runs_on, "attaquant")
        self.assertEqual(
            scenario.build_command(), ["/opt/attacks/dir_enum.sh", "cible-web"]
        )

    def test_api_enum_is_registered_under_reconnaissance(self):
        from lib.scenario import describe

        scenario = get_scenario("api_enum")
        self.assertEqual(scenario.expected_type, "web_scan")
        self.assertEqual(
            scenario.build_command(),
            ["/opt/attacks/http_probe.sh", "cible-web", "api_enum"],
        )
        self.assertEqual(describe("api_enum")["family"], "Reconnaissance")

    def test_sql_injection_passes_its_mode_to_the_probe(self):
        scenario = get_scenario("sql_injection")
        self.assertEqual(scenario.mitre, "T1190")
        self.assertEqual(scenario.expected_type, "http_request")
        self.assertEqual(
            scenario.build_command(),
            ["/opt/attacks/http_probe.sh", "cible-web", "sql_injection"],
        )

    def test_ssh_bruteforce_describes_the_expected_detection(self):
        scenario = get_scenario("ssh_bruteforce")
        self.assertEqual(scenario.technique, "ssh_bruteforce")
        self.assertEqual(scenario.expected_type, "auth_fail")
        self.assertEqual(scenario.target, "cible-ssh:22")
        self.assertEqual(scenario.mitre, "T1110.001")

    def test_every_scenario_has_a_french_label_and_known_family(self):
        from lib.scenario import FAMILIES, describe

        for name in SCENARIOS:
            info = describe(name)
            self.assertTrue(info["label"].strip(), f"{name} has no label")
            self.assertIn(info["family"], FAMILIES, f"{name}: {info['family']}")

    def test_describe_unknown_scenario_raises(self):
        from lib.scenario import describe

        with self.assertRaises(ValueError):
            describe("does_not_exist")

    def test_get_unknown_scenario_raises_with_names_listed(self):
        with self.assertRaises(ValueError) as caught:
            get_scenario("does_not_exist")
        self.assertIn("ssh_bruteforce", str(caught.exception))


class TestBuildCommand(unittest.TestCase):
    def test_ssh_bruteforce_builds_the_payload_call(self):
        scenario = get_scenario("ssh_bruteforce")
        command = scenario.build_command()
        self.assertEqual(
            command[:4],
            ["/opt/attacks/ssh_bruteforce.sh", "cible-ssh", "22", "admin"],
        )

    def test_ssh_bruteforce_defaults_to_a_large_burst(self):
        # The default run is a real brute force, not a token handful of tries.
        for name in ("ssh_bruteforce", "ssh_root_bruteforce"):
            attempts = int(get_scenario(name).build_command()[-1])
            self.assertGreaterEqual(attempts, 100, name)

    def test_parameter_can_be_overridden(self):
        scenario = get_scenario("ssh_bruteforce")
        self.assertEqual(scenario.build_command({"attempts": "50"})[-1], "50")

    def test_port_scan_builds_the_payload_call(self):
        scenario = get_scenario("port_scan")
        self.assertEqual(
            scenario.build_command(),
            ["/opt/attacks/port_scan.sh", "cible-ssh", "1-1024"],
        )


class TestRunScenario(unittest.TestCase):
    def _context(self, base):
        return RunContext.create(base_dir=Path(base), run_name="run-test")

    def test_runs_the_attack_then_writes_one_ground_truth_line(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = self._context(tmp)
            attacker = FakeAttacker()
            record = run_scenario(
                get_scenario("ssh_bruteforce"),
                run_context=ctx,
                attacker_ip="10.10.0.66",
                exec_attack=attacker,
                clock=_clock(1_000, 46_000),
            )

            # The attack command was actually launched, once.
            self.assertEqual(len(attacker.commands), 1)
            self.assertEqual(
                attacker.commands[0][:4],
                ["/opt/attacks/ssh_bruteforce.sh", "cible-ssh", "22", "admin"],
            )

            # Exactly one contract-conformant ground-truth line was written.
            lines = ctx.ground_truth_path.read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), 1)
            written = json.loads(lines[0])
            self.assertEqual(written["technique"], "ssh_bruteforce")
            self.assertEqual(written["expected_type"], "auth_fail")
            self.assertEqual(written["attacker"], "10.10.0.66")
            self.assertEqual(written["target"], "cible-ssh:22")
            self.assertEqual(written["start_ms"], 1_000)
            self.assertEqual(written["end_ms"], 46_000)
            self.assertEqual(written["id"], "run-test-001")

            # The returned record matches what was written.
            self.assertEqual(record.id, "run-test-001")

    def test_window_measured_around_the_attack(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = self._context(tmp)
            calls = []

            def clock():
                calls.append(len(calls))
                return 100 if len(calls) == 1 else 500

            def exec_attack(command):
                # start must be read before the attack, end after it.
                self.assertEqual(len(calls), 1)

            record = run_scenario(
                get_scenario("port_scan"),
                run_context=ctx,
                attacker_ip="10.10.0.66",
                exec_attack=exec_attack,
                clock=clock,
            )
            self.assertEqual((record.start_ms, record.end_ms), (100, 500))


if __name__ == "__main__":
    unittest.main()
