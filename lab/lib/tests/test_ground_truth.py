"""Tests for the ground-truth writer (contract: contracts/ground-truth.md)."""

import json
import tempfile
import unittest
from pathlib import Path

from lib.ground_truth import GroundTruthRecord, write_record


def _valid_record(**overrides):
    fields = dict(
        id="run1-003",
        technique="ssh_bruteforce",
        attacker="10.10.0.66",
        target="cible-ssh:22",
        start_ms=1760440000000,
        end_ms=1760440045000,
        expected_type="auth_fail",
        mitre="T1110.001",
    )
    fields.update(overrides)
    return GroundTruthRecord(**fields)


class TestGroundTruthRecord(unittest.TestCase):
    def test_to_dict_has_every_contract_field(self):
        record = _valid_record()
        self.assertEqual(
            set(record.to_dict()),
            {
                "id",
                "technique",
                "mitre",
                "attacker",
                "target",
                "start_ms",
                "end_ms",
                "expected_type",
            },
        )

    def test_mitre_is_optional_and_omitted_when_absent(self):
        record = _valid_record(mitre=None)
        self.assertNotIn("mitre", record.to_dict())

    def test_to_json_is_a_single_line_that_round_trips(self):
        line = _valid_record().to_json()
        self.assertNotIn("\n", line)
        self.assertEqual(json.loads(line)["technique"], "ssh_bruteforce")

    def test_rejects_end_before_start(self):
        with self.assertRaises(ValueError):
            _valid_record(start_ms=1760440045000, end_ms=1760440000000)

    def test_rejects_negative_timestamp(self):
        with self.assertRaises(ValueError):
            _valid_record(start_ms=-1)

    def test_rejects_empty_required_field(self):
        for field in ("id", "technique", "attacker", "target", "expected_type"):
            with self.assertRaises(ValueError, msg=field):
                _valid_record(**{field: ""})


class TestWriteRecord(unittest.TestCase):
    def test_append_writes_one_valid_json_line_per_record(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "ground-truth.jsonl"
            write_record(_valid_record(id="run1-001"), path)
            write_record(_valid_record(id="run1-002"), path)

            lines = path.read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), 2)
            ids = [json.loads(line)["id"] for line in lines]
            self.assertEqual(ids, ["run1-001", "run1-002"])

    def test_creates_parent_directory(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "2026-10-15" / "ground-truth.jsonl"
            write_record(_valid_record(), path)
            self.assertTrue(path.exists())


if __name__ == "__main__":
    unittest.main()
