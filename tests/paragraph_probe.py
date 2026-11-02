# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

FONT = Path(__file__).resolve().parent / "fixtures/shaping.ttf"


class ParagraphProbe(unittest.TestCase):
    def invoke(self, text, base="auto-ltr", language="en", success=True):
        with tempfile.TemporaryDirectory(prefix="hacker élite paragraph ") as directory:
            path = Path(directory) / "text.txt"
            path.write_bytes(text.encode("utf-8") if isinstance(text, str) else text)
            result = subprocess.run(
                [
                    str(PROBE),
                    "--paragraph",
                    str(DATA),
                    str(FONT),
                    "12",
                    base,
                    language,
                    str(path),
                ],
                check=False,
                cwd=directory,
                capture_output=True,
                encoding="utf-8",
                timeout=10,
            )
        self.assertEqual(result.returncode, 0 if success else 1, result.stderr)
        if success:
            self.assertEqual(result.stderr, "")
            return json.loads(result.stdout)
        self.assertEqual(result.stdout, "")
        return result.stderr

    def test_mixed_direction_and_byte_clusters(self):
        result = self.invoke("AبببΑ")
        self.assertEqual(result["base_level"], 0)
        self.assertEqual(
            [r["script"] for r in result["runs"]], ["Latn", "Arab", "Grek"]
        )
        self.assertEqual([g["cluster"] for g in result["runs"][1]["glyphs"]], [5, 3, 1])
        self.assertEqual([g["index"] for g in result["runs"][1]["glyphs"]], [11, 10, 9])
        rtl = self.invoke("بA")
        self.assertEqual(rtl["base_level"], 1)
        self.assertEqual([r["bytes"] for r in rtl["runs"]], [[2, 3], [0, 2]])

    def test_isolates_and_defaults(self):
        result = self.invoke("A\u2067ببب\u2069A")
        visible = [g for r in result["runs"] for g in r["glyphs"]]
        self.assertEqual([g["index"] for g in visible], [2, 11, 10, 9, 2])
        self.assertEqual([g["cluster"] for g in visible], [0, 8, 6, 4, 13])
        self.assertEqual(self.invoke(" ", base="auto-rtl")["base_level"], 1)
        self.assertEqual(self.invoke("")["runs"], [])
        self.assertEqual(self.invoke("fi")["runs"][0]["glyphs"][0]["index"], 6)

    def test_rejected_input_and_coverage(self):
        for text, diagnostic in [
            (b"\xff", "invalid UTF-8"),
            (b"A\0", "without NUL"),
            ("A\n", "separator"),
            ("A\t", "separator"),
            ("B", "missing glyph"),
        ]:
            self.assertIn(diagnostic, self.invoke(text, success=False))
        self.assertIn("Base direction", self.invoke("A", base="host", success=False))
        self.assertIn("language tag", self.invoke("", language="en_US", success=False))


if __name__ == "__main__":
    PROBE = Path(sys.argv.pop(1)).resolve()
    DATA = Path(sys.argv.pop(1)).resolve()
    unittest.main()
