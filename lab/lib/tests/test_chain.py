"""Tests for attack chains: ordered sequences of scenarios run under one lab
run, so the scorer sees a correlated kill chain (recon -> access -> exfil)
rather than isolated actions. Only the real launch lives outside; the
orchestration is driven with injected fakes here.
"""

import json
import tempfile
import unittest
from pathlib import Path

from lib.chain import CHAINS, get_chain, run_chain
from lib.run_context import RunContext
from lib.scenario import SCENARIOS, get_scenario


class TestChainRegistry(unittest.TestCase):
    def test_known_chains_are_registered(self):
        for name in ("ssh_breach", "web_breach", "poste_killchain", "full_breach"):
            self.assertIn(name, CHAINS)

    def test_every_step_is_a_known_scenario(self):
        for name, chain in CHAINS.items():
            self.assertTrue(chain.steps, f"{name} has no steps")
            for step in chain.steps:
                self.assertIn(step, SCENARIOS, f"{name}: unknown step {step}")

    def test_every_chain_has_a_description(self):
        for name, chain in CHAINS.items():
            self.assertTrue(chain.description.strip(), f"{name} has no description")

    def test_every_chain_has_a_french_label(self):
        for name, chain in CHAINS.items():
            self.assertTrue(chain.label.strip(), f"{name} has no label")

    def test_full_breach_runs_recon_before_exfiltration(self):
        steps = get_chain("full_breach").steps
        self.assertIn("port_scan", steps)
        self.assertIn("ssh_bruteforce", steps)
        self.assertIn("data_exfil", steps)
        self.assertLess(steps.index("port_scan"), steps.index("ssh_bruteforce"))
        self.assertLess(steps.index("ssh_bruteforce"), steps.index("data_exfil"))

    def test_get_unknown_chain_raises_with_names_listed(self):
        with self.assertRaises(ValueError) as caught:
            get_chain("does_not_exist")
        self.assertIn("full_breach", str(caught.exception))


class FakeLab:
    def __init__(self):
        self.executed = []

    def exec_on(self, host, command):
        self.executed.append((host, list(command)))

    def host_ip(self, host):
        return {"attaquant": "10.10.0.2", "cible-poste": "10.10.0.9"}.get(host, "10.10.0.2")


class TestRunChain(unittest.TestCase):
    def _clock(self):
        self._tick = getattr(self, "_tick", 0)

        def clock():
            self._tick += 1
            return self._tick * 1000

        return clock

    def test_runs_every_step_in_order_and_writes_one_line_each(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = RunContext.create(base_dir=Path(tmp), run_name="run-test")
            lab = FakeLab()
            chain = get_chain("poste_killchain")
            records = run_chain(
                chain,
                run_context=ctx,
                exec_on=lab.exec_on,
                host_ip=lab.host_ip,
                clock=self._clock(),
            )

            # One ground-truth record per step, in order, under one run.
            self.assertEqual(len(records), len(chain.steps))
            self.assertEqual([r.technique for r in records], list(chain.steps))
            self.assertEqual(records[0].id, "run-test-001")
            self.assertEqual(records[-1].id, f"run-test-{len(chain.steps):03d}")

            lines = ctx.ground_truth_path.read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), len(chain.steps))
            self.assertEqual(json.loads(lines[0])["technique"], chain.steps[0])

            # Each step was launched on the host its scenario runs on.
            for (host, _cmd), step in zip(lab.executed, chain.steps):
                self.assertEqual(host, get_scenario(step).runs_on)

    def test_on_step_is_called_after_each_step_with_its_position(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = RunContext.create(base_dir=Path(tmp), run_name="run-test")
            lab = FakeLab()
            chain = get_chain("poste_killchain")
            seen = []
            run_chain(
                chain,
                run_context=ctx,
                exec_on=lab.exec_on,
                host_ip=lab.host_ip,
                clock=self._clock(),
                on_step=lambda step, index, total: seen.append((step, index, total)),
            )

            self.assertEqual(len(seen), len(chain.steps))
            self.assertEqual([s for s, _, _ in seen], list(chain.steps))
            # 1-based position, so the UI can show "3/11" directly.
            self.assertEqual([i for _, i, _ in seen], list(range(1, len(chain.steps) + 1)))
            self.assertTrue(all(t == len(chain.steps) for _, _, t in seen))

    def test_on_step_is_optional(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = RunContext.create(base_dir=Path(tmp), run_name="run-test")
            lab = FakeLab()
            # Must not raise when the caller doesn't care about progress.
            run_chain(
                get_chain("ssh_breach"),
                run_context=ctx,
                exec_on=lab.exec_on,
                host_ip=lab.host_ip,
                clock=self._clock(),
            )

    def test_actor_ip_follows_the_host_each_step_runs_on(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = RunContext.create(base_dir=Path(tmp), run_name="run-test")
            lab = FakeLab()
            records = run_chain(
                get_chain("full_breach"),
                run_context=ctx,
                exec_on=lab.exec_on,
                host_ip=lab.host_ip,
                clock=self._clock(),
            )
            by_tech = {r.technique: r for r in records}
            # A post-ex step is observed from the poste, a scan from the attacker.
            self.assertEqual(by_tech["data_exfil"].attacker, "10.10.0.9")
            self.assertEqual(by_tech["port_scan"].attacker, "10.10.0.2")


if __name__ == "__main__":
    unittest.main()
