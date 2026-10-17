"""Attack scenarios: what to launch, and what the defender should then see.

A :class:`Scenario` ties a technique to the command run on the attacker box and
to the ground-truth record the action should produce. :func:`run_scenario`
measures the action's time window, launches it through an injected runner and
writes one ground-truth line (``contracts/ground-truth.md``). Only the actual
launch (Docker, network) lives outside this module, so the orchestration is
fully testable.
"""

from __future__ import annotations

from dataclasses import dataclass

from lib.ground_truth import GroundTruthRecord, write_record
from lib.run_context import RunContext


@dataclass(frozen=True)
class Scenario:
    name: str
    technique: str
    mitre: str
    target: str
    expected_type: str
    payload: tuple[str, ...]
    param: str | None = None
    default: str | None = None
    description: str = ""
    runs_on: str = "attaquant"

    def build_command(self, params: dict | None = None) -> list[str]:
        """Argv to run inside the attacker container for this scenario."""
        command = list(self.payload)
        if self.param is not None:
            value = (params or {}).get(self.param, self.default)
            command.append(str(value))
        return command


def _postex(
    name: str,
    mitre: str,
    expected_type: str,
    description: str,
    extra: tuple[str, ...] = (),
) -> Scenario:
    """Post-exploitation activity run ON the poste, observed by its host agent.

    These are benign, lab-only simulations: the "attacker" already has a foothold
    on cible-poste and the agent logs the resulting process and outbound-connection
    telemetry (``/var/log/lab/poste/agent.jsonl``). The attacker box is the only
    outside host they ever reach, on the isolated lab network.
    """
    return Scenario(
        name=name,
        technique=name,
        mitre=mitre,
        target="cible-poste",
        expected_type=expected_type,
        payload=(f"/opt/postex/{name}.sh", *extra),
        runs_on="cible-poste",
        description=description,
    )


def _web_probe(
    name: str, mitre: str, description: str, expected_type: str = "http_request"
) -> Scenario:
    """A web attack driven by the generic http_probe payload (mode = name)."""
    return Scenario(
        name=name,
        technique=name,
        mitre=mitre,
        target="cible-web:80",
        expected_type=expected_type,
        payload=("/opt/attacks/http_probe.sh", "cible-web", name),
        description=description,
    )


_SCENARIOS = (
    # --- SSH and network ---
    Scenario(
        name="ssh_bruteforce",
        technique="ssh_bruteforce",
        mitre="T1110.001",
        target="cible-ssh:22",
        expected_type="auth_fail",
        payload=("/opt/attacks/ssh_bruteforce.sh", "cible-ssh", "22", "admin"),
        param="attempts",
        default="120",
        description="Rafale de connexions SSH avec des mots de passe courants pour deviner le compte admin.",
    ),
    Scenario(
        name="ssh_root_bruteforce",
        technique="ssh_root_bruteforce",
        mitre="T1110.001",
        target="cible-ssh:22",
        expected_type="auth_fail",
        payload=("/opt/attacks/ssh_bruteforce.sh", "cible-ssh", "22", "root"),
        param="attempts",
        default="120",
        description="Brute force SSH visant directement le compte root.",
    ),
    Scenario(
        name="ssh_user_enum",
        technique="ssh_user_enum",
        mitre="T1087.001",
        target="cible-ssh:22",
        expected_type="auth_fail",
        payload=("/opt/attacks/ssh_user_enum.sh", "cible-ssh", "22"),
        description="Teste des noms d'utilisateurs courants pour repérer les comptes existants.",
    ),
    Scenario(
        name="port_scan",
        technique="port_scan",
        mitre="T1046",
        target="cible-ssh:1-1024",
        expected_type="port_scan",
        payload=("/opt/attacks/port_scan.sh", "cible-ssh"),
        param="ports",
        default="1-1024",
        description="Balayage des ports TCP pour cartographier les services ouverts.",
    ),
    Scenario(
        name="service_version_scan",
        technique="service_version_scan",
        mitre="T1046",
        target="cible-ssh:1-1024",
        expected_type="port_scan",
        payload=("/opt/attacks/service_version_scan.sh", "cible-ssh"),
        description="Scan des ports avec détection de la version des services.",
    ),
    # --- Web: content discovery ---
    Scenario(
        name="web_scan",
        technique="web_scan",
        mitre="T1595.003",
        target="cible-web:80",
        expected_type="web_scan",
        payload=("/opt/attacks/web_scan.sh", "cible-web"),
        description="Parcourt des chemins web courants pour découvrir des pages cachées.",
    ),
    _web_probe("git_dump", "T1213", "Tente de récupérer un dépôt .git exposé pour reconstituer le code source.", "web_scan"),
    _web_probe("backup_hunt", "T1595.003", "Cherche des sauvegardes et fichiers sensibles laissés accessibles.", "web_scan"),
    Scenario(
        name="dir_enum",
        technique="dir_enum",
        mitre="T1595.003",
        target="cible-web:80",
        expected_type="web_scan",
        payload=("/opt/attacks/dir_enum.sh", "cible-web"),
        description="Énumération de répertoires et de fichiers avec gobuster pour découvrir des chemins cachés.",
    ),
    # --- Web: injection and input abuse ---
    _web_probe("sqli_login", "T1190", "Injection SQL sur le formulaire de connexion pour le contourner."),
    _web_probe("sql_injection", "T1190", "Injection SQL ciblée sur les endpoints vulnérables de DVWA et Juice Shop."),
    _web_probe("sqli_union", "T1190", "Injection SQL de type UNION pour extraire des données de la base."),
    _web_probe("xss_reflected", "T1059.007", "Injecte un script dans un paramètre renvoyé tel quel (XSS réfléchi)."),
    _web_probe("xss_stored", "T1059.007", "Soumet un script qui sera stocké puis réaffiché (XSS stocké)."),
    _web_probe("lfi", "T1083", "Tente d'inclure un fichier local du serveur via un paramètre."),
    _web_probe("path_traversal", "T1083", "Remonte l'arborescence avec ../ pour lire des fichiers hors racine."),
    _web_probe("cmd_injection", "T1059", "Injecte une commande système dans un paramètre vulnérable."),
    _web_probe("ssti", "T1190", "Injecte une expression de template évaluée côté serveur."),
    _web_probe("xxe", "T1190", "Envoie un XML avec une entité externe pour lire un fichier du serveur."),
    _web_probe("open_redirect", "T1189", "Teste une redirection ouverte vers un domaine externe."),
    _web_probe("idor_enum", "T1190", "Énumère des identifiants d'objets pour accéder à ceux d'autres utilisateurs."),
    _web_probe("file_upload_webshell", "T1505.003", "Tente de téléverser un fichier exécutable (webshell)."),
    # --- Web: credential attacks ---
    _web_probe("default_login", "T1078.001", "Essaie des identifiants par défaut courants.", "auth_fail"),
    _web_probe("http_login_bruteforce", "T1110.001", "Brute force du formulaire de connexion HTTP.", "auth_fail"),
    # --- Post-exploitation on the poste (host telemetry: new_process / outbound_conn) ---
    _postex(
        "host_recon",
        "T1082",
        "new_process",
        "Reconnaissance système après compromission (id, uname, sudo -l, lecture de /etc/passwd).",
    ),
    _postex(
        "suspicious_download",
        "T1105",
        "new_process",
        "Télécharge un outil depuis la machine attaquante et le rend exécutable.",
        extra=("attaquant",),
    ),
    _postex(
        "reverse_shell",
        "T1059.004",
        "outbound_conn",
        "Ouvre un shell qui se reconnecte vers la machine attaquante (reverse shell simulé).",
        extra=("attaquant", "4444"),
    ),
    _postex(
        "c2_beacon",
        "T1071.001",
        "outbound_conn",
        "Battements réguliers vers un faux serveur de commande (beaconing HTTP).",
        extra=("attaquant", "8"),
    ),
    _postex(
        "data_exfil",
        "T1048.003",
        "outbound_conn",
        "Exfiltre une fausse archive de données vers la machine attaquante.",
        extra=("attaquant", "9001"),
    ),
    _postex(
        "persistence_cron",
        "T1053.003",
        "new_process",
        "Installe une tâche cron de persistance qui rappellera l'attaquant.",
    ),
)

SCENARIOS: dict[str, Scenario] = {s.name: s for s in _SCENARIOS}


def get_scenario(name: str) -> Scenario:
    try:
        return SCENARIOS[name]
    except KeyError:
        available = ", ".join(sorted(SCENARIOS))
        raise ValueError(f"unknown scenario '{name}'; available: {available}") from None


def run_scenario(
    scenario: Scenario,
    *,
    run_context: RunContext,
    attacker_ip: str,
    exec_attack,
    clock,
    params: dict | None = None,
) -> GroundTruthRecord:
    """Launch one scenario and record its ground truth.

    ``exec_attack(command)`` runs the attack (e.g. in the attacker container);
    ``clock()`` returns the current epoch in milliseconds. Both are injected so
    tests drive the whole flow without Docker.
    """
    start_ms = clock()
    exec_attack(scenario.build_command(params))
    end_ms = clock()

    record = GroundTruthRecord(
        id=run_context.next_id(),
        technique=scenario.technique,
        mitre=scenario.mitre,
        attacker=attacker_ip,
        target=scenario.target,
        start_ms=start_ms,
        end_ms=end_ms,
        expected_type=scenario.expected_type,
    )
    run_context.ensure_dir()
    write_record(record, run_context.ground_truth_path)
    return record
