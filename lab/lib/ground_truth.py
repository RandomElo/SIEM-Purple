"""Ground-truth records emitted by the lab.

One JSON object per offensive action, written as JSON Lines to
``runs/<date>/ground-truth.jsonl``. Format: ``contracts/ground-truth.md``.
The SIEM never reads this during detection; only the scorer reads it afterwards.
"""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path

_REQUIRED_TEXT_FIELDS = ("id", "technique", "attacker", "target", "expected_type")


@dataclass(frozen=True)
class GroundTruthRecord:
    """A single offensive action, as the defender should ideally observe it."""

    id: str
    technique: str
    attacker: str
    target: str
    start_ms: int
    end_ms: int
    expected_type: str
    mitre: str | None = None

    def __post_init__(self) -> None:
        for field in _REQUIRED_TEXT_FIELDS:
            value = getattr(self, field)
            if not isinstance(value, str) or not value.strip():
                raise ValueError(f"field '{field}' must be a non-empty string")
        for field in ("start_ms", "end_ms"):
            value = getattr(self, field)
            if not isinstance(value, int) or value < 0:
                raise ValueError(f"field '{field}' must be an epoch in ms (>= 0)")
        if self.end_ms < self.start_ms:
            raise ValueError("end_ms must not be before start_ms")

    def to_dict(self) -> dict:
        """Ordered dict following the contract; ``mitre`` omitted when absent."""
        record: dict = {"id": self.id, "technique": self.technique}
        if self.mitre is not None:
            record["mitre"] = self.mitre
        record["attacker"] = self.attacker
        record["target"] = self.target
        record["start_ms"] = self.start_ms
        record["end_ms"] = self.end_ms
        record["expected_type"] = self.expected_type
        return record

    def to_json(self) -> str:
        """Compact single-line JSON (one JSON Lines entry, no trailing newline)."""
        return json.dumps(self.to_dict(), separators=(",", ":"))


def write_record(record: GroundTruthRecord, path: Path) -> None:
    """Append ``record`` as one JSON line, creating parent directories."""
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("a", encoding="utf-8") as handle:
        handle.write(record.to_json() + "\n")
