"""Attack chains: ordered sequences of scenarios run as one campaign.

A real intrusion is a chain of steps (recon, access, post-exploitation,
exfiltration), not an isolated action. A :class:`Chain` names such a sequence of
existing scenarios; :func:`run_chain` runs them in order under a single
:class:`~lib.run_context.RunContext`, so each step writes its own ground-truth
line with sequential ids and ordered time windows. The scorer then correlates
them into a kill chain. Only the real launch (Docker, network) is injected, so
the orchestration stays fully testable.
"""

from __future__ import annotations

from dataclasses import dataclass

from lib.ground_truth import GroundTruthRecord
from lib.run_context import RunContext
from lib.scenario import get_scenario, run_scenario


@dataclass(frozen=True)
class Chain:
    name: str
    label: str
    description: str
    steps: tuple[str, ...]


_CHAINS = (
    Chain(
        name="ssh_breach",
        label="Intrusion SSH",
        description="Reconnaissance réseau puis accès : scan de ports, versions, énumération d'utilisateurs et brute force SSH.",
        steps=("port_scan", "service_version_scan", "ssh_user_enum", "ssh_bruteforce"),
    ),
    Chain(
        name="web_breach",
        label="Compromission web",
        description="Attaque web de bout en bout : découverte de contenu et d'API, scan, injection SQL et dépôt de webshell.",
        steps=("dir_enum", "api_enum", "web_scan", "sql_injection", "file_upload_webshell"),
    ),
    Chain(
        name="poste_killchain",
        label="Kill chain du poste",
        description="Post-exploitation complète du poste : reconnaissance, découverte réseau, accès aux identifiants, élévation, téléchargement d'outil, reverse shell, déplacement latéral, beacon C2, exfiltration, effacement de traces et persistance.",
        steps=(
            "host_recon",
            "network_discovery",
            "credential_access",
            "privilege_escalation",
            "suspicious_download",
            "reverse_shell",
            "lateral_movement",
            "c2_beacon",
            "data_exfil",
            "defense_evasion",
            "persistence_cron",
        ),
    ),
    Chain(
        name="full_breach",
        label="Intrusion complète bout en bout",
        description="Chaîne complète bout en bout : reconnaissance et accès SSH, puis post-exploitation du poste jusqu'à l'exfiltration, l'effacement de traces et la persistance.",
        steps=(
            "port_scan",
            "service_version_scan",
            "ssh_user_enum",
            "ssh_bruteforce",
            "host_recon",
            "network_discovery",
            "credential_access",
            "privilege_escalation",
            "suspicious_download",
            "reverse_shell",
            "lateral_movement",
            "c2_beacon",
            "data_exfil",
            "defense_evasion",
            "persistence_cron",
        ),
    ),
)

CHAINS: dict[str, Chain] = {c.name: c for c in _CHAINS}


def get_chain(name: str) -> Chain:
    try:
        return CHAINS[name]
    except KeyError:
        available = ", ".join(sorted(CHAINS))
        raise ValueError(f"unknown chain '{name}'; available: {available}") from None


def run_chain(
    chain: Chain,
    *,
    run_context: RunContext,
    exec_on,
    host_ip,
    clock,
    params: dict | None = None,
    on_step=None,
) -> list[GroundTruthRecord]:
    """Run every step of ``chain`` in order, under one run.

    ``exec_on(host, command)`` launches a command on a lab host and ``host_ip(host)``
    gives that host's IP; both are injected so tests drive the chain without
    Docker. Each step runs on the host its scenario declares (``runs_on``) and is
    recorded as that host's action, matching how the SIEM observes it.

    ``on_step(name, index, total)``, if given, is called right after each step
    finishes (``index`` is 1-based, so the UI can show "3/11" directly) - lets
    a caller show live progress instead of only a start/end message.
    """
    records: list[GroundTruthRecord] = []
    total = len(chain.steps)
    for index, name in enumerate(chain.steps, start=1):
        scenario = get_scenario(name)
        host = scenario.runs_on

        def exec_attack(command, _host=host):
            exec_on(_host, command)

        record = run_scenario(
            scenario,
            run_context=run_context,
            attacker_ip=host_ip(host),
            exec_attack=exec_attack,
            clock=clock,
            params=params,
        )
        records.append(record)
        if on_step is not None:
            on_step(name, index, total)
    return records
