# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise audit updates on a temporary checklist."""

from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from tools.audit_coverage import MAX_SCOPE_WORDS, refresh

AUDIT = """# Audit

<!-- audit-coverage:start -->

stale

<!-- audit-coverage:end -->

| Partial credit | Scope | Rows |
| ---: | --- | --- |
| 75% | Most | 2 |
| 50% | Some | - |

| # | Capability | Status | Evidence |
| --- | --- | --- | --- |
| 1 | A | Done | a |
| 2 | B | Partial | b |
| 3 | C | Open | c |
| 4 | D | Excluded | d |
"""


class AuditCoverage(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.path = Path(directory.name) / "AUDIT.md"

    def test_check_then_refresh(self):
        self.path.write_text(AUDIT)
        with self.assertRaisesRegex(ValueError, "stale"):
            refresh(self.path, False)
        self.assertEqual(self.path.read_text(), AUDIT)
        refresh(self.path, True)
        result = self.path.read_text()
        self.assertIn("**33%**", result)
        self.assertIn("**≈58%**", result)
        self.assertIn("1.75 of 3", result)
        self.assertIn("1 Done, 1 Partial, 1 Open", result)
        self.assertTrue(result.endswith(AUDIT.split("stale")[1]))
        refresh(self.path, False)

    def test_promotion_and_rounding(self):
        self.path.write_text(AUDIT.replace("B | Partial", "B | Done")
                             .replace("Most | 2", "Most | -")
                             .replace("D | Excluded", "D | Partial")
                             .replace("Some | -", "Some | 4"))
        refresh(self.path, True)
        result = self.path.read_text()
        self.assertIn("**50%**", result)
        self.assertIn("**≈63%**", result)

    def test_scope_word_limit_counts_link_labels(self):
        scope = " ".join(["word"] * (MAX_SCOPE_WORDS - 2))
        row = f"| 2 | B | Partial | {scope} [detailed contract](docs/long%20path.md) |"
        self.path.write_text(AUDIT.replace("| 2 | B | Partial | b |", row))
        refresh(self.path, True)
        oversized = self.path.read_text().replace("[detailed contract]", "[detailed current contract]")
        self.path.write_text(oversized)
        with self.assertRaisesRegex(ValueError, r"row 2 .* exceeds"):
            refresh(self.path, True)
        self.assertEqual(self.path.read_text(), oversized)

    def test_invalid_inputs_leave_file_intact(self):
        for original, replacement in [
            ("Most | 2", "Most | -"), ("Some | -", "Some | 2"),
            ("Most | 2", "Most | 2, 4"), ("75%", "100%"),
            ("3 | C", "2 | C"), ("D | Excluded", "D | Unknown"),
            ("| 3 | C", "\n| 3 | C"), ("audit-coverage:end", "missing"),
        ]:
            with self.subTest(replacement=replacement):
                invalid = AUDIT.replace(original, replacement)
                self.path.write_text(invalid)
                with self.assertRaises(ValueError):
                    refresh(self.path, True)
                self.assertEqual(self.path.read_text(), invalid)


if __name__ == "__main__":
    unittest.main()
