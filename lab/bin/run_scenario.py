#!/usr/bin/env python3
"""Run one attack scenario against the lab and record its ground truth.

All the orchestration lives in :func:`lib.scenario.run_scenario` (tested). This
entrypoint only wires in the real, untestable I/O: reading the attacker's IP
and launching the payload through ``docker compose exec``.

    python3 bin/run_scenario.py ssh_bruteforce
    ATTEMPTS=50 python3 bin/run_scenario.py ssh_bruteforce
    PORTS=1-1024 python3 bin/run_scenario.py port_scan
"""

import os
import subprocess
import sys
import time
from pathlib import Path

LAB_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(LAB_DIR))

from lib.run_context import RunContext  # noqa: E402
from lib.scenario import get_scenario, run_scenario  # noqa: E402

RUNS_DIR = Path(os.environ.get("LAB_RUNS_DIR", LAB_DIR / "runs"))


def _compose(*args: str) -> str:
    return subprocess.run(
        ["docker", "compose", *args],
        cwd=LAB_DIR,
        check=True,
        capture_output=True,
        text=True,
    ).stdout


def _container_ip(container: str) -> str:
    return _compose("exec", "-T", container, "hostname", "-i").strip().split()[0]


def _params_from_env() -> dict:
    params = {}
    if "ATTEMPTS" in os.environ:
        params["attempts"] = os.environ["ATTEMPTS"]
    if "PORTS" in os.environ:
        params["ports"] = os.environ["PORTS"]
    return params


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if len(argv) != 1:
        print("usage: run_scenario.py <scenario>", file=sys.stderr)
        return 1

    try:
        scenario = get_scenario(argv[0])
    except ValueError as error:
        print(f"run_scenario: {error}", file=sys.stderr)
        return 2

    # Create the shared network/volume if missing, then make sure the attacker
    # box is up (it is the connect-back target for post-exploitation payloads).
    subprocess.run([str(LAB_DIR / "bin" / "ensure_shared.sh")], cwd=LAB_DIR, check=True)
    _compose("up", "-d", "attaquant")

    # The scenario runs on the attacker box by default, or on the compromised
    # poste for post-exploitation; its own telemetry is what the SIEM sees, so
    # that host is the observed actor in the ground truth.
    host = scenario.runs_on
    if host != "attaquant":
        _compose("up", "-d", host)
    attacker_ip = _container_ip(host)
    run_context = RunContext.create(RUNS_DIR)

    def exec_attack(command):
        _compose("exec", "-T", host, *command)

    record = run_scenario(
        scenario,
        run_context=run_context,
        attacker_ip=attacker_ip,
        exec_attack=exec_attack,
        clock=lambda: int(time.time() * 1000),
        params=_params_from_env(),
    )
    print(f"{scenario.name}: {record.id} -> {run_context.ground_truth_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
