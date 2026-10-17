"""Actions behind the lab-control API: list the bank, deploy, run a scenario.

Each action that changes the running lab shells out to the existing scripts
(``bin/deploy.sh``, ``bin/run_scenario.py``) through an injectable ``runner`` so
tests never touch Docker. Names are validated against the bank and against a
fixed scenario whitelist before anything is executed, so a request body can
never turn into an arbitrary command.
"""

from __future__ import annotations

import json
import os
import re
import subprocess
import sys
import time
from pathlib import Path

LAB_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(LAB_DIR))

from lib.chain import CHAINS  # noqa: E402
from lib.machine_bank import get_machine, load_bank  # noqa: E402
from lib.scenario import SCENARIOS, describe  # noqa: E402

DEFAULT_BANK = LAB_DIR / "bank"

# Only registered scenarios and chains may be launched from the web page.
KNOWN_SCENARIOS = frozenset(SCENARIOS)
KNOWN_CHAINS = frozenset(CHAINS)


class LabActionError(ValueError):
    """An action could not run (Docker missing, command failed, ...).

    Subclasses ValueError so the router maps it to a clean 400 with a readable
    message instead of letting a traceback escape as a 500.
    """


def _run(runner, command, env=None):
    try:
        runner(command, check=True, capture_output=True, text=True, env=env)
    except FileNotFoundError:
        raise LabActionError(
            "Docker introuvable : est-il installé et démarré ?"
        ) from None
    except subprocess.CalledProcessError as error:
        detail = (getattr(error, "stderr", "") or "").lower()
        if "permission denied" in detail and "docker.sock" in detail:
            raise LabActionError(
                "Accès au démon Docker refusé (socket /var/run/docker.sock). "
                "Ajoute ton utilisateur au groupe docker une seule fois "
                "(sudo usermod -aG docker $USER), puis déconnecte-toi et "
                "reconnecte-toi : ensuite plus aucun sudo. Alternative sans sudo : "
                "Docker rootless. Ne lance jamais le labo avec sudo."
            ) from None
        if "cannot connect to the docker daemon" in detail:
            raise LabActionError(
                "Le démon Docker ne répond pas : est-il démarré "
                "(sudo systemctl start docker, ou Docker Desktop) ?"
            ) from None
        raise LabActionError(
            f"la commande a échoué (code {error.returncode}). "
            "Docker est-il démarré ? Voir la console du serveur pour le détail."
        ) from None


class LabActions:
    def __init__(self, bank_dir: Path = DEFAULT_BANK, lab_dir: Path = LAB_DIR, runner=subprocess.run, spawn=None):
        self._bank_dir = Path(bank_dir)
        self._lab_dir = Path(lab_dir)
        self._runner = runner
        # How a long background task is run. Default is synchronous (runs inline);
        # the web server injects a threaded spawn so a minutes-long chain does not
        # hold the HTTP request open (which the browser reads as "injoignable").
        self._spawn = spawn or (lambda fn: fn())

    def list_machines(self) -> list[dict]:
        bank = load_bank(self._bank_dir)
        return [
            {
                "name": m.name,
                "service": m.service,
                "source": m.source,
                "category": m.category,
                "severity": m.severity,
                "summary": m.summary or m.description,
                "description": m.description,
                "telemetry_ready": m.telemetry_ready,
                "tags": list(m.tags),
                "vulnerabilities": list(m.vulnerabilities),
                "misconfigurations": list(m.misconfigurations),
                "attacks": list(m.attacks),
            }
            for m in (bank[name] for name in sorted(bank))
        ]

    def list_scenarios(self) -> list[dict]:
        return [
            {
                "name": s.name,
                "label": describe(s.name)["label"],
                "family": describe(s.name)["family"],
                "description": s.description,
                "technique": s.technique,
                "mitre": s.mitre,
                "target": s.target,
                "expected_type": s.expected_type,
                "param": s.param,
                "default": s.default,
            }
            for s in (SCENARIOS[name] for name in sorted(SCENARIOS))
        ]

    def list_chains(self) -> list[dict]:
        return [
            {
                "name": c.name,
                "label": c.label,
                "description": c.description,
                "steps": list(c.steps),
            }
            for c in (CHAINS[name] for name in sorted(CHAINS))
        ]

    def deploy(self, name: str) -> dict:
        bank = load_bank(self._bank_dir)
        machine = get_machine(bank, name)  # raises ValueError if unknown
        try:
            _run(self._runner, [str(self._lab_dir / "bin" / "deploy.sh"), machine.name])
        except LabActionError as error:
            self.log_event("deploy", machine.name, ok=False, message=str(error))
            raise
        self._record_deploy(machine.service, machine.name)
        self.log_event("deploy", machine.name, ok=True, message=f"déployée ({machine.service})")
        return {"machine": machine.name, "service": machine.service}

    def run_scenario(self, name: str, params: dict | None = None) -> dict:
        if name not in KNOWN_SCENARIOS:
            raise ValueError(
                f"unknown scenario '{name}'; available: {sorted(KNOWN_SCENARIOS)}"
            )
        env = self._scenario_env(params)  # validates params, raises on bad input
        # Go through the generic Python entrypoint, which handles every
        # registered scenario (the scenarios/*.sh files are only CLI shortcuts).
        entry = self._lab_dir / "bin" / "run_scenario.py"
        try:
            _run(self._runner, [sys.executable, str(entry), name], env=env)
        except LabActionError as error:
            self.log_event("attack", name, ok=False, message=str(error))
            raise
        self.log_event("attack", name, ok=True, message="vérité terrain écrite")
        return {"scenario": name}

    @staticmethod
    def _scenario_env(params: dict | None):
        """Turn the page's tunable params into env vars for run_scenario.py.

        Only ``attempts`` and ``ports`` are honoured, and both are strictly
        validated: they are passed to the lab scripts, never to a shell, but we
        still refuse anything that is not a plain count or port range.
        """
        if not params:
            return None
        env = dict(os.environ)
        if "attempts" in params and params["attempts"] not in (None, ""):
            value = str(params["attempts"])
            if not value.isdigit():
                raise ValueError("'attempts' doit être un nombre")
            env["ATTEMPTS"] = value
        if "ports" in params and params["ports"] not in (None, ""):
            value = str(params["ports"])
            if not re.fullmatch(r"[0-9]+(-[0-9]+)?(,[0-9]+(-[0-9]+)?)*", value):
                raise ValueError("'ports' doit être une liste/plage de ports (ex. 1-1024)")
            env["PORTS"] = value
        return env

    def run_chain(self, name: str) -> dict:
        if name not in KNOWN_CHAINS:
            raise ValueError(
                f"unknown chain '{name}'; available: {sorted(KNOWN_CHAINS)}"
            )
        # A chain runs many scenarios in a row and can take minutes, so it runs
        # in the background: the page gets an immediate answer and follows the
        # progress through the events log, instead of holding the request open.
        self.log_event("chain", name, ok=True, message="chaîne lancée (plusieurs étapes, suivre le journal)")
        entry = self._lab_dir / "bin" / "run_chain.py"

        def task():
            try:
                _run(self._runner, [sys.executable, str(entry), name])
            except LabActionError as error:
                self.log_event("chain", name, ok=False, message=str(error))
            else:
                self.log_event("chain", name, ok=True, message="chaîne terminée")

        self._spawn(task)
        return {"chain": name, "started": True}

    # --- events log ------------------------------------------------------
    def _events_file(self) -> Path:
        return Path(
            os.environ.get("LAB_EVENTS_FILE", self._lab_dir / "control" / "events.jsonl")
        )

    def log_event(self, kind: str, name: str, ok: bool = True, message: str = "") -> dict:
        event = {
            "ts_ms": int(time.time() * 1000),
            "kind": kind,
            "name": name,
            "ok": ok,
            "message": message,
        }
        path = self._events_file()
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("a", encoding="utf-8") as handle:
            handle.write(json.dumps(event) + "\n")
        return event

    def list_events(self, limit: int = 80) -> list[dict]:
        path = self._events_file()
        if not path.exists():
            return []
        events = []
        for line in path.read_text(encoding="utf-8").splitlines()[-limit:]:
            try:
                events.append(json.loads(line))
            except ValueError:
                pass
        events.reverse()  # newest first
        return events

    # --- deployed-machine state + container status -----------------------
    def _state_file(self) -> Path:
        return Path(
            os.environ.get("LAB_STATE_FILE", self._lab_dir / "control" / "state.json")
        )

    def _load_state(self) -> dict:
        path = self._state_file()
        if path.exists():
            try:
                return json.loads(path.read_text(encoding="utf-8"))
            except ValueError:
                return {}
        return {}

    def _record_deploy(self, service: str, machine: str) -> None:
        state = self._load_state()
        state[service] = machine
        path = self._state_file()
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(json.dumps(state), encoding="utf-8")

    def list_status(self) -> list[dict]:
        """Per-service container state, plus which machine is deployed there."""
        running: dict[str, bool] = {}
        try:
            result = self._runner(
                ["docker", "compose", "ps", "--format", "{{.Service}} {{.State}}"],
                cwd=self._lab_dir,
                capture_output=True,
                text=True,
                check=False,
            )
            for line in (getattr(result, "stdout", "") or "").splitlines():
                parts = line.split()
                if len(parts) >= 2:
                    running[parts[0]] = parts[1] == "running"
        except Exception:  # noqa: BLE001 - status must never crash the page
            pass

        state = self._load_state()
        services = sorted(set(running) | set(state))
        return [
            {"service": s, "running": running.get(s, False), "machine": state.get(s)}
            for s in services
        ]
