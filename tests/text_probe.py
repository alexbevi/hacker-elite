# SPDX-License-Identifier: GPL-3.0-or-later

import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


class TextProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite Unicode text ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.input = self.root / "input.txt"
        self.insert = self.root / "insert.txt"

    def invoke(self, text, *operations, success=True):
        self.input.write_bytes(text.encode("utf-8") if isinstance(text, str) else text)
        result = subprocess.run(
            [str(PROBE), str(DATA), str(self.input), *map(str, operations)],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=15,
        )
        self.assertEqual(result.returncode, 0 if success else 1, result.stderr)
        if success:
            self.assertEqual(result.stderr, "")
            return json.loads(result.stdout)
        self.assertEqual(result.stdout, "")
        return result.stderr

    def test_grapheme_prefixes_and_cursor_movement(self):
        clusters = ["e\u0301", "👩🏽‍💻", "🇨🇦", "\r\n", "각", "क्ष", "1️⃣", "✈️"]
        text = "".join(clusters)
        result = self.invoke(
            text,
            "--reveal",
            0,
            "--reveal",
            1,
            "--reveal",
            2,
            "--reveal",
            999,
            "--previous",
            "--previous",
        )
        expected = [0]
        for cluster in clusters:
            expected.append(expected[-1] + len(cluster.encode("utf-8")))
        self.assertEqual(result["byte_offsets"], expected)
        self.assertEqual(
            (result["graphemes"], result["caret"], result["caret_byte"]),
            (8, 6, expected[6]),
        )
        self.assertEqual(
            [item["text"] for item in result["reveals"]],
            ["", clusters[0], "".join(clusters[:2]), text],
        )
        empty = self.invoke(
            "", "--previous", "--next", "--delete", "--backspace", "--reveal", 5
        )
        self.assertEqual(
            (empty["text"], empty["byte_offsets"], empty["caret"]), ("", [0], 0)
        )

    def test_whole_cluster_edits_and_joining(self):
        self.insert.write_text("\u200d", encoding="utf-8")
        result = self.invoke("👩💻", "--caret", 1, "--insert", self.insert)
        self.assertEqual(
            (result["text"], result["byte_offsets"], result["caret"]),
            ("👩‍💻", [0, 11], 1),
        )
        result = self.invoke("🇨x🇦", "--caret", 1, "--delete")
        self.assertEqual((result["text"], result["caret_byte"]), ("🇨🇦", 8))
        self.insert.write_text("é", encoding="utf-8")
        result = self.invoke("Ae\u0301B", "--replace", 1, 2, self.insert)
        self.assertEqual(
            (result["text"], result["caret"], result["byte_offsets"]),
            ("AéB", 2, [0, 1, 3, 4]),
        )
        result = self.invoke("Ae\u0301B", "--caret", 2, "--backspace", "--delete")
        self.assertEqual((result["text"], result["caret"]), ("A", 1))

    def test_invalid_utf8_nul_ranges_and_operation_arguments(self):
        for value in [
            b"\xff",
            b"\xc0\xaf",
            b"\xed\xa0\x80",
            b"\xf4\x90\x80\x80",
            b"\xe2\x82",
        ]:
            self.assertIn("Invalid UTF-8", self.invoke(value, success=False))
        self.assertIn("NUL", self.invoke(b"a\0b", success=False))
        self.assertIn("Caret exceeds", self.invoke("é", "--caret", 2, success=False))
        self.assertIn(
            "unsigned grapheme", self.invoke("é", "--caret", -1, success=False)
        )
        self.assertIn(
            "Missing operation", self.invoke("é", "--replace", 0, success=False)
        )
        self.assertIn("1 MiB", self.invoke(b"x" * (1024 * 1024 + 1), success=False))
        self.insert.write_bytes(b"\xff")
        self.assertIn(
            "Invalid UTF-8", self.invoke("é", "--insert", self.insert, success=False)
        )


if __name__ == "__main__":
    PROBE = Path(sys.argv.pop(1)).resolve()
    DATA = Path(sys.argv.pop(1)).resolve()
    unittest.main()
