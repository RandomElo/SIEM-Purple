"""The bank of deliberately misconfigured target machines.

Each machine is a sub-directory of ``lab/bank/`` holding a ``machine.json``
manifest and a ``Dockerfile``. A manifest describes which lab service the
machine plays (``cible-ssh`` / ``cible-web`` / ``cible-poste``, see
``contracts/lab.md``), the telemetry it emits, its misconfigurations and its
test-only credentials. Nothing here is a real secret.
"""

from __future__ import annotations

import json
from dataclasses import dataclass, field
from pathlib import Path

MANIFEST_FILENAME = "machine.json"

# Lab services defined by contracts/lab.md; a machine plays one of them.
KNOWN_SERVICES = frozenset({"cible-ssh", "cible-web", "cible-poste"})


@dataclass(frozen=True)
class Machine:
    name: str
    service: str
    description: str
    telemetry: tuple[str, ...]
    misconfigurations: tuple[str, ...]
    credentials: tuple[dict, ...]
    listens: tuple[dict, ...]
    # Deployment: either built from a local Dockerfile, or pulled as an image
    # from an existing bank of vulnerable targets (DVWA, Juice Shop, ...).
    image: str | None = None
    # Card fields for the control page.
    summary: str = ""
    source: str = ""
    category: str = ""
    severity: str = ""
    vulnerabilities: tuple[dict, ...] = ()
    attacks: tuple[str, ...] = ()
    telemetry_ready: bool = True
    # Short vulnerability labels shown as pills on the card (top-right).
    tags: tuple[str, ...] = ()
    # Deployment extras for image-backed targets that need more than the image:
    # ``env`` is passed to the image, ``database`` describes a companion DB
    # container to start alongside it (e.g. DVNA needs MySQL). See deploy.sh.
    env: dict = field(default_factory=dict)
    database: dict | None = None


def load_machine(manifest_path: Path) -> Machine:
    """Read and validate one ``machine.json`` manifest."""
    manifest_path = Path(manifest_path)
    data = json.loads(manifest_path.read_text(encoding="utf-8"))

    name = data.get("name", "")
    if not isinstance(name, str) or not name.strip():
        raise ValueError(f"{manifest_path}: 'name' must be a non-empty string")

    service = data.get("service", "")
    if service not in KNOWN_SERVICES:
        raise ValueError(
            f"{manifest_path}: unknown service '{service}', "
            f"expected one of {sorted(KNOWN_SERVICES)}"
        )

    telemetry = tuple(data.get("telemetry", ()))
    if not telemetry:
        raise ValueError(f"{manifest_path}: 'telemetry' must list at least one path")

    image = data.get("image") or None
    has_dockerfile = (manifest_path.parent / "Dockerfile").is_file()
    if not image and not has_dockerfile:
        raise ValueError(
            f"{manifest_path}: a machine must define 'image' or ship a Dockerfile"
        )

    return Machine(
        name=name,
        service=service,
        description=data.get("description", ""),
        telemetry=telemetry,
        misconfigurations=tuple(data.get("misconfigurations", ())),
        credentials=tuple(data.get("credentials", ())),
        listens=tuple(data.get("listens", ())),
        image=image,
        summary=data.get("summary", data.get("description", "")),
        source=data.get("source", ""),
        category=data.get("category", ""),
        severity=data.get("severity", ""),
        vulnerabilities=tuple(data.get("vulnerabilities", ())),
        attacks=tuple(data.get("attacks", ())),
        telemetry_ready=bool(data.get("telemetry_ready", True)),
        tags=tuple(data.get("tags", ())),
        env=dict(data.get("env", {})),
        database=data.get("database") or None,
    )


def load_bank(bank_dir: Path) -> dict[str, Machine]:
    """Load every ``machine.json`` under ``bank_dir``, keyed by machine name."""
    bank_dir = Path(bank_dir)
    bank: dict[str, Machine] = {}
    for manifest_path in sorted(bank_dir.glob(f"*/{MANIFEST_FILENAME}")):
        machine = load_machine(manifest_path)
        if machine.name in bank:
            raise ValueError(f"duplicate machine name '{machine.name}' in {bank_dir}")
        bank[machine.name] = machine
    return bank


def get_machine(bank: dict[str, Machine], name: str) -> Machine:
    """Return the named machine or raise with the available names listed."""
    try:
        return bank[name]
    except KeyError:
        available = ", ".join(sorted(bank)) or "(none)"
        raise ValueError(
            f"unknown machine '{name}'; available: {available}"
        ) from None
