# SPDX-License-Identifier: GPL-3.0-or-later
"""Check reports from the standalone opening observer."""

import copy
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest


TOOL = Path(__file__).resolve().parents[1] / "tools" / "opening_trace.py"


class OpeningTrace(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory(prefix="he opening trace ")
        self.addCleanup(work.cleanup)
        self.left = Path(work.name) / "left.json"
        self.right = Path(work.name) / "right.json"
        self.report = {
            "provider": "org.example.fixture",
            "gameplay_sha256": "a" * 64,
            "date": 12345,
            "rank": 0,
            "initial_random_state": 7,
            "companies": [{"name": "Fixture Services", "type": 2}],
            "financial_banks": [{"address": "fixture-bank", "account_count": 2}],
            "requests": [
                {"operation": "company_index", "first": 1, "second": 1, "result": 1},
                {"operation": "random31", "first": 0, "second": 2147483647, "result": 41},
                {"operation": "random", "first": 0, "second": 2, "result": 2},
            ],
            "random_state": 10,
            "offers": [{"id": 2, "type": 3, "date": 12340, "payment": 500, "difficulty": 5}],
        }
        self.left.write_text(json.dumps(self.report))

    def run_compare(self, report, code):
        self.right.write_text(json.dumps(report))
        result = subprocess.run([sys.executable, str(TOOL), str(self.left), str(self.right)],
                                capture_output=True, text=True, timeout=5)
        self.assertEqual(result.returncode, code, result.stderr or result.stdout)
        return result

    def test_reports_equal_only_for_recorded_requests(self):
        report = copy.deepcopy(self.report)
        report["requests"] = report["requests"][:1] + [report["requests"][1]] * 128
        self.left.write_text(json.dumps(report))
        result = json.loads(self.run_compare(report, 0).stdout)
        self.assertEqual(result["status"], "observed-equal")
        self.assertEqual(result["counts"], {"rng": 128, "index": 1})

    def test_captured_inputs_take_precedence_over_requests(self):
        report = copy.deepcopy(self.report)
        report["financial_banks"][0]["account_count"] += 1
        report["requests"][2]["second"] = 3
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual(result["status"], "input-mismatch")
        self.assertEqual(result["field"], "financial_banks")

    def test_checkpoint_digest_takes_precedence_when_present_on_both_sides(self):
        report = dict(self.report, checkpoint_sha256="a" * 64)
        self.left.write_text(json.dumps(report))
        result = json.loads(self.run_compare(dict(report, checkpoint_sha256="b" * 64), 1).stdout)
        self.assertEqual(result["status"], "input-mismatch")
        self.assertEqual(result["field"], "checkpoint_sha256")

    def test_same_account_count_can_hide_a_different_selector_order(self):
        report = dict(self.report, financial_account_order=[
            {"address": "fixture-bank", "account_numbers": [50, 3]},
        ])
        self.left.write_text(json.dumps(report))
        report["financial_account_order"][0]["account_numbers"] = [3, 50]
        report["requests"][2]["second"] = 3
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["field"]), ("input-mismatch", "financial_account_order"))

    def test_older_report_can_compare_with_an_ordered_report(self):
        report = dict(self.report, financial_account_order=[
            {"address": "fixture-bank", "account_numbers": [50, 3]},
        ])
        result = json.loads(self.run_compare(report, 0).stdout)
        self.assertIn("omitted financial account order", result["note"])

    def test_account_order_must_agree_with_bank_summary(self):
        for address, numbers in [("other-bank", [50, 3]), ("fixture-bank", [50]), ("fixture-bank", [True, 3]),
                                 ("fixture-bank", [50, 50]), ("fixture-bank", [2**31, 50])]:
            with self.subTest(address=address, numbers=numbers):
                report = dict(self.report, financial_account_order=[{"address": address, "account_numbers": numbers}])
                self.run_compare(report, 2)
        report = dict(self.report, financial_banks=None, financial_account_order=None)
        self.left.write_text(json.dumps(report))
        self.run_compare(report, 0)

    def test_first_computer_slot_mismatch_precedes_request_mismatch(self):
        bank = dict(address="fixture-bank", name="Fixture Bank", company="Fixture Services",
                    type=8, running=True, targetable=True)
        report = dict(self.report, computers=[dict(bank, address="control"), bank])
        self.left.write_text(json.dumps(report))
        self.assertEqual(json.loads(self.run_compare(report, 0).stdout)["status"], "observed-equal")
        report["computers"][1]["targetable"] = False
        report["requests"][2]["second"] = 3
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["field"], result["slot"]), ("input-mismatch", "computers", 2))
        self.assertTrue(result["left"]["targetable"])
        self.assertFalse(result["right"]["targetable"])
        report["computers"][1]["targetable"] = 0
        self.run_compare(report, 2)

    def test_older_report_omits_computer_inputs(self):
        result = json.loads(self.run_compare(dict(self.report, computers=[]), 0).stdout)
        self.assertIn("omitted computer registration inputs", result["note"])

    def test_first_changed_request_is_numbered_within_its_category(self):
        report = copy.deepcopy(self.report)
        report["requests"][2]["second"] = 3
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["lane"], result["index"]), ("request-mismatch", "rng", 2))

    def test_result_changes_are_distinct_from_bounds(self):
        report = copy.deepcopy(self.report)
        report["requests"][1]["result"] = 42
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["lane"], result["index"]), ("result-mismatch", "rng", 1))

    def test_different_interleaving_of_identical_categories_is_detected(self):
        one, two, three = self.report["requests"]
        report = dict(self.report, requests=[two, one, three])
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["index"]), ("order-mismatch", 1))

    def test_earlier_interleaving_change_wins_over_later_request_change(self):
        one, two, three = self.report["requests"]
        report = dict(self.report, requests=[two, one, dict(three, second=3)])
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["index"]), ("order-mismatch", 1))

    def test_earlier_index_change_wins_over_later_rng_change(self):
        one, two, three = self.report["requests"]
        report = dict(self.report, requests=[dict(one, result=2), two, dict(three, second=3)])
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["lane"], result["index"]),
                         ("result-mismatch", "index", 1))

    def test_missing_index_prefix_wins_over_later_rng_change(self):
        _, two, three = self.report["requests"]
        report = dict(self.report, requests=[two, dict(three, second=3)])
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["lane"], result["index"]),
                         ("prefix-length-mismatch", "index", 1))
        self.assertIsNone(result["right"])

    def test_shorter_prefix_and_changed_outcome_are_distinct(self):
        report = dict(self.report, requests=self.report["requests"][:-1])
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["lane"]), ("prefix-length-mismatch", "rng"))
        report = dict(self.report, random_state=11)
        result = json.loads(self.run_compare(report, 1).stdout)
        self.assertEqual((result["status"], result["field"]), ("outcome-mismatch", "random_state"))

    def test_missing_field_and_unknown_requests_reject(self):
        report = copy.deepcopy(self.report)
        del report["companies"]
        self.run_compare(report, 2)
        report = copy.deepcopy(self.report)
        report["requests"][0]["operation"] = "unknown"
        self.run_compare(report, 2)

    def test_linux_compatible_state_reports(self):
        state = {"algorithm": "linux-glibc", "oldest": 30, "words": [1] * 31}
        report = dict(self.report, initial_random_state=state, random_state=dict(state, oldest=0))
        self.left.write_text(json.dumps(report))
        self.run_compare(report, 0)
        self.run_compare(dict(report, random_state=dict(state, oldest=31)), 2)


if __name__ == "__main__":
    unittest.main()
