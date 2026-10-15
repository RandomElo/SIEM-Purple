"""Tests for the run context (date folder, ground-truth path, action ids)."""

import tempfile
import unittest
from datetime import datetime, timezone
from pathlib import Path

from lib.run_context import RunContext


class TestRunContext(unittest.TestCase):
    def _context(self, base):
        fixed = datetime(2026, 10, 15, 15, 30, 0, tzinfo=timezone.utc)
        return RunContext.create(base_dir=Path(base), now=fixed)

    def test_run_dir_is_base_slash_date(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = self._context(tmp)
            self.assertEqual(ctx.run_dir, Path(tmp) / "2026-10-15")

    def test_ground_truth_path_sits_in_the_run_dir(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = self._context(tmp)
            self.assertEqual(
                ctx.ground_truth_path, Path(tmp) / "2026-10-15" / "ground-truth.jsonl"
            )

    def test_next_id_increments_with_a_zero_padded_sequence(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = self._context(tmp)
            first, second, third = ctx.next_id(), ctx.next_id(), ctx.next_id()
            self.assertTrue(first.endswith("-001"))
            self.assertTrue(second.endswith("-002"))
            self.assertTrue(third.endswith("-003"))
            self.assertNotEqual(first, second)

    def test_ensure_dir_creates_the_run_dir(self):
        with tempfile.TemporaryDirectory() as tmp:
            ctx = self._context(tmp)
            self.assertFalse(ctx.run_dir.exists())
            ctx.ensure_dir()
            self.assertTrue(ctx.run_dir.is_dir())


if __name__ == "__main__":
    unittest.main()
