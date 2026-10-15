"""Tests for the lab-control actions (bank listing, guarded shell-outs)."""

import os
import subprocess
import tempfile
import types
import unittest
from pathlib import Path

from control.actions import LabActionError, LabActions

LAB_DIR = Path(__file__).resolve().parents[2]


class RecordingRunner:
    def __init__(self):
        self.calls = []

    def __call__(self, cmd, **kwargs):
        self.calls.append(list(cmd))


class TestLabActions(unittest.TestCase):
    def _actions(self):
        return LabActions(runner=RecordingRunner())

    def test_list_machines_uses_the_shipped_bank(self):
        actions = self._actions()
        names = [m["name"] for m in actions.list_machines()]
        self.assertIn("ssh_weak_password", names)

    def test_list_scenarios_returns_names_and_descriptions(self):
        actions = self._actions()
        scenarios = actions.list_scenarios()
        self.assertTrue(scenarios)
        first = scenarios[0]
        self.assertIn("name", first)
        self.assertTrue(first["description"].strip())

    def test_deploy_runs_deploy_script_with_the_machine_name(self):
        runner = RecordingRunner()
        actions = LabActions(runner=runner)
        actions.deploy("ssh_weak_password")
        self.assertEqual(len(runner.calls), 1)
        self.assertIn("ssh_weak_password", runner.calls[0])
        self.assertTrue(runner.calls[0][0].endswith("deploy.sh"))

    def test_deploy_unknown_machine_raises_without_running_anything(self):
        runner = RecordingRunner()
        actions = LabActions(runner=runner)
        with self.assertRaises(ValueError):
            actions.deploy("does_not_exist")
        self.assertEqual(runner.calls, [])

    def test_run_scenario_rejects_unknown_name_without_shelling_out(self):
        runner = RecordingRunner()
        actions = LabActions(runner=runner)
        with self.assertRaises(ValueError):
            actions.run_scenario("rm -rf /")
        self.assertEqual(runner.calls, [])

    def test_run_known_scenario_invokes_the_generic_entrypoint(self):
        runner = RecordingRunner()
        actions = LabActions(runner=runner)
        actions.run_scenario("ssh_bruteforce")
        self.assertEqual(len(runner.calls), 1)
        call = runner.calls[0]
        self.assertTrue(call[-2].endswith("run_scenario.py"))
        self.assertEqual(call[-1], "ssh_bruteforce")

    def test_deploy_turns_a_missing_docker_into_a_clean_error(self):
        def runner(cmd, **kwargs):
            raise FileNotFoundError("docker")

        actions = LabActions(runner=runner)
        with self.assertRaises(LabActionError) as caught:
            actions.deploy("ssh_weak_password")
        self.assertIn("Docker", str(caught.exception))
        # LabActionError is a ValueError so the router maps it to a 400.
        self.assertIsInstance(caught.exception, ValueError)

    def test_scenario_turns_a_failed_command_into_a_clean_error(self):
        def runner(cmd, **kwargs):
            raise subprocess.CalledProcessError(1, cmd)

        actions = LabActions(runner=runner)
        with self.assertRaises(LabActionError):
            actions.run_scenario("ssh_bruteforce")

    def test_docker_socket_permission_error_explains_the_fix(self):
        def runner(cmd, **kwargs):
            raise subprocess.CalledProcessError(
                1, cmd,
                stderr="permission denied while trying to connect to the Docker "
                "API at unix:///var/run/docker.sock",
            )

        actions = LabActions(runner=runner)
        with self.assertRaises(LabActionError) as caught:
            actions.deploy("ssh_weak_password")
        message = str(caught.exception).lower()
        self.assertIn("docker", message)
        self.assertIn("groupe", message)  # tells how to fix without daily sudo

    def test_daemon_not_running_is_reported_as_such(self):
        def runner(cmd, **kwargs):
            raise subprocess.CalledProcessError(
                1, cmd, stderr="Cannot connect to the Docker daemon at ...",
            )

        actions = LabActions(runner=runner)
        with self.assertRaises(LabActionError) as caught:
            actions.deploy("ssh_weak_password")
        self.assertIn("démon", str(caught.exception).lower())


class TestEventsAndStatus(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        tmp = Path(self._tmp.name)
        self._saved = {k: os.environ.get(k) for k in ("LAB_EVENTS_FILE", "LAB_STATE_FILE")}
        os.environ["LAB_EVENTS_FILE"] = str(tmp / "events.jsonl")
        os.environ["LAB_STATE_FILE"] = str(tmp / "state.json")

    def tearDown(self):
        for k, v in self._saved.items():
            if v is None:
                os.environ.pop(k, None)
            else:
                os.environ[k] = v
        self._tmp.cleanup()

    def test_log_and_list_events_newest_first(self):
        actions = LabActions(runner=RecordingRunner())
        actions.log_event("attack", "web_scan", True, "ok")
        actions.log_event("attack", "lfi", False, "échec")
        events = actions.list_events()
        self.assertEqual(events[0]["name"], "lfi")  # newest first
        self.assertEqual(events[0]["ok"], False)
        self.assertIn("ts_ms", events[0])

    def test_deploy_logs_an_event_and_records_the_machine(self):
        actions = LabActions(runner=RecordingRunner())
        actions.deploy("ssh_weak_password")
        events = actions.list_events()
        self.assertTrue(
            any(e["kind"] == "deploy" and e["name"] == "ssh_weak_password" for e in events)
        )
        status = {s["service"]: s for s in actions.list_status()}
        self.assertEqual(status["cible-ssh"]["machine"], "ssh_weak_password")

    def test_failed_attack_is_logged_as_not_ok(self):
        def runner(cmd, **kwargs):
            raise subprocess.CalledProcessError(1, cmd)

        actions = LabActions(runner=runner)
        with self.assertRaises(LabActionError):
            actions.run_scenario("web_scan")
        events = actions.list_events()
        self.assertEqual(events[0]["kind"], "attack")
        self.assertFalse(events[0]["ok"])

    def test_list_status_marks_running_containers(self):
        def ps_runner(cmd, **kwargs):
            return types.SimpleNamespace(
                stdout="cible-ssh running\nattaquant exited\n", returncode=0
            )

        actions = LabActions(runner=ps_runner)
        status = {s["service"]: s for s in actions.list_status()}
        self.assertTrue(status["cible-ssh"]["running"])
        self.assertFalse(status["attaquant"]["running"])


if __name__ == "__main__":
    unittest.main()
