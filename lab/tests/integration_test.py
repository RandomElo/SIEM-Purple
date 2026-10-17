#!/usr/bin/env python3
"""Full-chain integration test against real Docker (see integration_test.sh).

Deploys a real SSH target (ssh_weak_password) and a real web target
(web_dir_listing), then runs every registered scenario against them and checks:
 - the scenario exits cleanly and writes a ground-truth line for its technique,
 - telemetry actually lands in the shared log volume (auth.log / access.log).

Exits non-zero if any attack fails. This is the chain that must be green after
any change to an attack, a payload or a target.
"""

import json
import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path

LAB = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(LAB))

from lib.scenario import SCENARIOS  # noqa: E402

VOLUME = "siem-purple-lab-logs"


def run(cmd, **kw):
    return subprocess.run(cmd, cwd=LAB, text=True, capture_output=True, **kw)


def volume_file(path: str) -> str:
    r = run([
        "docker", "run", "--rm", "-v", f"{VOLUME}:/logs:ro",
        "debian:12-slim", "sh", "-c", f"cat /logs/{path} 2>/dev/null | wc -l",
    ])
    return r.stdout.strip()


def setup():
    print("== préparation (réseau, attaquant, cibles) ==")
    subprocess.run([str(LAB / "bin" / "ensure_shared.sh")], cwd=LAB, check=True)
    # reset telemetry so the counts below are meaningful
    run(["docker", "run", "--rm", "-v", f"{VOLUME}:/logs", "debian:12-slim",
         "sh", "-c", "rm -f /logs/ssh/auth.log /logs/web/access.log /logs/poste/agent.jsonl"])
    run(["docker", "compose", "up", "-d", "--build", "attaquant"], check=False)
    for machine in ("ssh_weak_password", "web_dir_listing", "poste_default"):
        r = run([str(LAB / "bin" / "deploy.sh"), machine])
        if r.returncode != 0:
            print(f"  échec déploiement {machine}:\n{r.stderr}")
            sys.exit(1)
    time.sleep(6)  # let sshd / nginx come up


def run_all_attacks() -> dict:
    results = {}
    base = Path(tempfile.mkdtemp(prefix="lab-integ-"))
    for name in sorted(SCENARIOS):
        env = dict(os.environ)
        env["LAB_RUNS_DIR"] = str(base / name)
        env["ATTEMPTS"] = "3"
        r = run([sys.executable, str(LAB / "bin" / "run_scenario.py"), name], env=env)
        ok = r.returncode == 0
        detail = ""
        if ok:
            files = list((base / name).rglob("ground-truth.jsonl"))
            if len(files) != 1:
                ok, detail = False, "pas de vérité terrain"
            else:
                rec = json.loads(files[0].read_text().splitlines()[0])
                if rec.get("technique") != name:
                    ok, detail = False, "technique inattendue"
        else:
            detail = (r.stderr or r.stdout).strip().splitlines()[-1:] or ["erreur"]
            detail = detail[0] if isinstance(detail, list) else detail
        results[name] = (ok, detail)
        print(f"  {'OK ' if ok else 'ÉCHEC'}  {name}{'' if ok else ' -> ' + str(detail)}")
    return results


def check_telemetry() -> dict:
    checks = {}
    auth = volume_file("ssh/auth.log")
    web = volume_file("web/access.log")
    poste = volume_file("poste/agent.jsonl")
    checks["auth.log alimenté"] = (auth.isdigit() and int(auth) > 0, f"{auth} lignes")
    checks["access.log alimenté"] = (web.isdigit() and int(web) > 0, f"{web} lignes")
    checks["agent.jsonl alimenté"] = (poste.isdigit() and int(poste) > 0, f"{poste} lignes")
    for label, (ok, info) in checks.items():
        print(f"  {'OK ' if ok else 'ÉCHEC'}  {label} ({info})")
    return checks


def teardown():
    run(["docker", "compose", "down"], check=False)


def main() -> int:
    try:
        setup()
        print("\n== attaques (chaîne complète) ==")
        attacks = run_all_attacks()
        print("\n== télémétrie ==")
        telem = check_telemetry()
    finally:
        teardown()

    failed = [n for n, (ok, _) in attacks.items() if not ok]
    failed += [n for n, (ok, _) in telem.items() if not ok]
    total = len(attacks) + len(telem)
    print(f"\n== résultat : {total - len(failed)}/{total} OK ==")
    if failed:
        print("échecs : " + ", ".join(failed))
        return 1
    print("chaîne complète verte.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
