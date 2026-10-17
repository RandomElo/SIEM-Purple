"""Tests for the lab-control HTTP routing (no sockets, no Docker)."""

import json
import unittest

from control.router import handle


class FakeActions:
    def __init__(self):
        self.deployed = []
        self.scenarios = []
        self.machines = [{"name": "ssh_weak_password", "service": "cible-ssh"}]

    def list_machines(self):
        return self.machines

    def list_scenarios(self):
        return [{"name": "ssh_bruteforce", "description": "rafale de logins SSH"}]

    def list_status(self):
        return [{"service": "cible-ssh", "running": True, "machine": "ssh_weak_password"}]

    def list_events(self):
        return [{"ts_ms": 1, "kind": "deploy", "name": "ssh_weak_password", "ok": True}]

    def deploy(self, name):
        if name == "unknown":
            raise ValueError("unknown machine 'unknown'; available: ssh_weak_password")
        self.deployed.append(name)
        return {"machine": name, "service": "cible-ssh"}

    def run_scenario(self, name, params=None):
        if name == "nope":
            raise ValueError("unknown scenario 'nope'")
        self.scenarios.append(name)
        self.scenario_params = params
        return {"scenario": name, "ground_truth": "runs/2026-10-15/ground-truth.jsonl"}

    def list_chains(self):
        return [{"name": "full_breach", "description": "chaîne complète", "steps": ["port_scan"]}]

    def run_chain(self, name):
        if name == "nope":
            raise ValueError("unknown chain 'nope'")
        self.chains = getattr(self, "chains", [])
        self.chains.append(name)
        return {"chain": name}


class TestRouter(unittest.TestCase):
    def setUp(self):
        self.actions = FakeActions()

    def _handle(self, method, path, body=None):
        raw = json.dumps(body).encode() if body is not None else b""
        return handle(method, path, raw, self.actions)

    def test_list_machines(self):
        resp = self._handle("GET", "/api/machines")
        self.assertEqual(resp.status, 200)
        self.assertEqual(json.loads(resp.body)[0]["name"], "ssh_weak_password")

    def test_list_scenarios(self):
        resp = self._handle("GET", "/api/scenarios")
        self.assertEqual(resp.status, 200)
        self.assertEqual(json.loads(resp.body)[0]["name"], "ssh_bruteforce")

    def test_list_status(self):
        resp = self._handle("GET", "/api/status")
        self.assertEqual(resp.status, 200)
        self.assertEqual(json.loads(resp.body)[0]["service"], "cible-ssh")

    def test_list_events(self):
        resp = self._handle("GET", "/api/events")
        self.assertEqual(resp.status, 200)
        self.assertEqual(json.loads(resp.body)[0]["kind"], "deploy")

    def test_deploy_calls_actions(self):
        resp = self._handle("POST", "/api/deploy", {"name": "ssh_weak_password"})
        self.assertEqual(resp.status, 200)
        self.assertEqual(self.actions.deployed, ["ssh_weak_password"])

    def test_deploy_without_name_is_400(self):
        resp = self._handle("POST", "/api/deploy", {})
        self.assertEqual(resp.status, 400)
        self.assertEqual(self.actions.deployed, [])

    def test_deploy_unknown_machine_is_400(self):
        resp = self._handle("POST", "/api/deploy", {"name": "unknown"})
        self.assertEqual(resp.status, 400)

    def test_run_scenario_calls_actions(self):
        resp = self._handle("POST", "/api/scenario", {"name": "ssh_bruteforce"})
        self.assertEqual(resp.status, 200)
        self.assertEqual(self.actions.scenarios, ["ssh_bruteforce"])

    def test_unknown_scenario_is_400(self):
        resp = self._handle("POST", "/api/scenario", {"name": "nope"})
        self.assertEqual(resp.status, 400)

    def test_run_scenario_forwards_params(self):
        resp = self._handle(
            "POST", "/api/scenario", {"name": "ssh_bruteforce", "params": {"attempts": "7"}}
        )
        self.assertEqual(resp.status, 200)
        self.assertEqual(self.actions.scenario_params, {"attempts": "7"})

    def test_list_chains(self):
        resp = self._handle("GET", "/api/chains")
        self.assertEqual(resp.status, 200)
        self.assertEqual(json.loads(resp.body)[0]["name"], "full_breach")

    def test_run_chain_calls_actions(self):
        resp = self._handle("POST", "/api/chain", {"name": "full_breach"})
        self.assertEqual(resp.status, 200)
        self.assertEqual(self.actions.chains, ["full_breach"])

    def test_unknown_chain_is_400(self):
        resp = self._handle("POST", "/api/chain", {"name": "nope"})
        self.assertEqual(resp.status, 400)

    def test_unknown_route_is_404(self):
        resp = self._handle("GET", "/api/nope")
        self.assertEqual(resp.status, 404)

    def test_unexpected_action_failure_becomes_a_json_500(self):
        class Boom(FakeActions):
            def deploy(self, name):
                raise RuntimeError("docker daemon not reachable")

        resp = handle("POST", "/api/deploy", b'{"name":"x"}', Boom())
        self.assertEqual(resp.status, 500)
        self.assertIn("docker daemon", json.loads(resp.body)["error"])


if __name__ == "__main__":
    unittest.main()
