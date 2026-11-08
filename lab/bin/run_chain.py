#!/usr/bin/env python3
"""Run one attack chain against the lab and record its ground truth.

A chain is an ordered sequence of scenarios run as a single campaign (see
:mod:`lib.chain`); each step writes its own ground-truth line under one run, so
the scorer sees a correlated kill chain. All the orchestration lives in
:func:`lib.chain.run_chain` (tested); this entrypoint only wires in the real,
untestable I/O: bringing lab hosts up, reading their IPs and launching payloads
through ``docker compose exec``.

    python3 bin/run_chain.py full_breach
    python3 bin/run_chain.py web_breach
"""

import os
import subprocess
import sys
import time
from pathlib import Path

LAB_DIR = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(LAB_DIR))

from lib.chain import get_chain, run_chain  # noqa: E402
from lib.events import append_event  # noqa: E402
from lib.run_context import RunContext  # noqa: E402
from lib.scenario import describe, get_scenario  # noqa: E402

RUNS_DIR = Path(os.environ.get("LAB_RUNS_DIR", LAB_DIR / "runs"))
EVENTS_FILE = Path(os.environ.get("LAB_EVENTS_FILE", LAB_DIR / "control" / "events.jsonl"))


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


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if len(argv) != 1:
        print("usage: run_chain.py <chain>", file=sys.stderr)
        return 1

    try:
        chain = get_chain(argv[0])
    except ValueError as error:
        print(f"run_chain: {error}", file=sys.stderr)
        return 2

    # Create the shared network/volume if missing, then bring up every host the
    # chain touches (the attacker box is always needed: it is the connect-back
    # target for post-exploitation steps).
    subprocess.run([str(LAB_DIR / "bin" / "ensure_shared.sh")], cwd=LAB_DIR, check=True)
    hosts = {get_scenario(step).runs_on for step in chain.steps} | {"attaquant"}
    for host in sorted(hosts):
        _compose("up", "-d", host)

    run_context = RunContext.create(RUNS_DIR)

    def exec_on(host, command):
        _compose("exec", "-T", host, *command)

    def on_step(step_name, index, total):
        label = describe(step_name)["label"]
        append_event(
            EVENTS_FILE,
            "chain_step",
            chain.name,
            message=f"{label} ({index}/{total})",
            extra={"step": step_name, "step_label": label, "index": index, "total": total},
        )

    records = run_chain(
        chain,
        run_context=run_context,
        exec_on=exec_on,
        host_ip=_container_ip,
        clock=lambda: int(time.time() * 1000),
        on_step=on_step,
    )
    print(f"{chain.name}: {len(records)} étapes -> {run_context.ground_truth_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
