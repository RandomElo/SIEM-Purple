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

    def test_list_scenarios_carries_french_label_and_family(self):
        actions = self._actions()
        by_name = {s["name"]: s for s in actions.list_scenarios()}
        bf = by_name["ssh_bruteforce"]
        self.assertEqual(bf["family"], "Force brute")
        self.assertTrue(bf["label"].strip())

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

    def test_run_scenario_passes_tunable_params_as_env(self):
        captured = {}

        def runner(cmd, **kwargs):
            captured["env"] = kwargs.get("env")

        actions = LabActions(runner=runner)
        actions.run_scenario("ssh_bruteforce", {"attempts": "50"})
        self.assertEqual(captured["env"]["ATTEMPTS"], "50")

    def test_run_scenario_rejects_a_bad_param_value(self):
        actions = LabActions(runner=RecordingRunner())
        with self.assertRaises(ValueError):
            actions.run_scenario("port_scan", {"ports": "1-10; rm -rf /"})

    def test_list_scenarios_exposes_its_tunable_param(self):
        by_name = {s["name"]: s for s in self._actions().list_scenarios()}
        self.assertEqual(by_name["ssh_bruteforce"]["param"], "attempts")
        self.assertTrue(by_name["ssh_bruteforce"]["default"])

    def test_list_chains_returns_names_descriptions_and_steps(self):
        actions = self._actions()
        chains = actions.list_chains()
        self.assertTrue(chains)
        names = [c["name"] for c in chains]
        self.assertIn("full_breach", names)
        full = next(c for c in chains if c["name"] == "full_breach")
        self.assertTrue(full["description"].strip())
        self.assertIn("ssh_bruteforce", full["steps"])

    def test_run_chain_rejects_unknown_name_without_shelling_out(self):
        runner = RecordingRunner()
        actions = LabActions(runner=runner)
        with self.assertRaises(ValueError):
            actions.run_chain("rm -rf /")
        self.assertEqual(runner.calls, [])

    def test_run_known_chain_invokes_the_chain_entrypoint(self):
        runner = RecordingRunner()
        actions = LabActions(runner=runner)
        actions.run_chain("full_breach")
        self.assertEqual(len(runner.calls), 1)
        call = runner.calls[0]
        self.assertTrue(call[-2].endswith("run_chain.py"))
        self.assertEqual(call[-1], "full_breach")

    def test_run_chain_runs_in_background_and_returns_immediately(self):
        # A chain can take minutes; the HTTP call must not block on it, or the
        # browser gives up ("serveur injoignable"). The heavy work is handed to
        # an injected spawn instead of running inline.
        runner = RecordingRunner()
        deferred = []
        actions = LabActions(runner=runner, spawn=lambda fn: deferred.append(fn))
        result = actions.run_chain("full_breach")
        self.assertTrue(result.get("started"))
        self.assertEqual(result["chain"], "full_breach")
        self.assertEqual(len(deferred), 1)      # work was deferred...
        self.assertEqual(runner.calls, [])      # ...not run inline
        deferred[0]()                            # running it now does the launch
        self.assertEqual(len(runner.calls), 1)

    def test_run_chain_logs_launch_and_completion_under_different_kinds(self):
        # The live progress checklist (static/index.html) watches /api/events
        # for the *last* "chain" event to know the run is over. If launch and
        # completion shared the same kind, the checklist would treat the
        # launch message itself as "finished" and turn every step green
        # before anything actually ran - a real bug found live, not guessed.
        # Isolated events file: this must never touch the real
        # control/events.jsonl that the running lab page reads.
        with tempfile.TemporaryDirectory() as tmp:
            saved = os.environ.get("LAB_EVENTS_FILE")
            os.environ["LAB_EVENTS_FILE"] = str(Path(tmp) / "events.jsonl")
            try:
                runner = RecordingRunner()
                deferred = []
                actions = LabActions(runner=runner, spawn=lambda fn: deferred.append(fn))
                actions.run_chain("full_breach")
                deferred[0]()

                events = actions.list_events()
            finally:
                if saved is None:
                    os.environ.pop("LAB_EVENTS_FILE", None)
                else:
                    os.environ["LAB_EVENTS_FILE"] = saved

        kinds_for_full_breach = [e["kind"] for e in events if e["name"] == "full_breach"]
        self.assertIn("chain_start", kinds_for_full_breach)
        self.assertIn("chain", kinds_for_full_breach)
        self.assertNotEqual(kinds_for_full_breach.count("chain"), 2, "launch must not also be logged as 'chain'")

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
