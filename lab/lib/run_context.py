"""Per-run bookkeeping: the dated output folder and sequential action ids.

The ground truth of one lab session lives in ``<base>/<date>/ground-truth.jsonl``
(see ``contracts/lab.md``). Each action gets a unique id such as
``run-20261015-153000-003`` so the scorer can match it to an alert.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime, timezone
from pathlib import Path

GROUND_TRUTH_FILENAME = "ground-truth.jsonl"


@dataclass
class RunContext:
    base_dir: Path
    date: str
    run_name: str
    _seq: int = field(default=0, repr=False)

    @classmethod
    def create(
        cls, base_dir: Path, now: datetime | None = None, run_name: str | None = None
    ) -> "RunContext":
        now = now or datetime.now(timezone.utc)
        return cls(
            base_dir=Path(base_dir),
            date=now.strftime("%Y-%m-%d"),
            run_name=run_name or now.strftime("run-%Y%m%d-%H%M%S"),
        )

    @property
    def run_dir(self) -> Path:
        return self.base_dir / self.date

    @property
    def ground_truth_path(self) -> Path:
        return self.run_dir / GROUND_TRUTH_FILENAME

    def ensure_dir(self) -> Path:
        self.run_dir.mkdir(parents=True, exist_ok=True)
        return self.run_dir

    def next_id(self) -> str:
        self._seq += 1
        return f"{self.run_name}-{self._seq:03d}"
