# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

FONT = Path(__file__).resolve().parent / "fixtures/shaping.ttf"


class WrapProbe(unittest.TestCase):
    def invoke(self, text, width="19", language="en", success=True):
        with tempfile.TemporaryDirectory(prefix="hacker élite wrapping ") as directory:
            file = Path(directory) / "text.txt"
            file.write_bytes(text.encode("utf-8") if isinstance(text, str) else text)
            result = subprocess.run(
                [
                    str(PROBE),
                    "--wrap",
                    str(DATA),
                    str(FONT),
                    "12",
                    "auto-ltr",
                    language,
                    width,
                    str(file),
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

    def test_words_and_reshape(self):
        result = self.invoke("AV AV")
        self.assertEqual([l["bytes"] for l in result["lines"]], [[0, 3], [3, 5]])
        self.assertEqual(result["lines"][0]["content_last"], 2)
        self.assertEqual([l["advance"] for l in result["lines"]], [1216, 1216])
        self.assertTrue(all(not l["overflow"] for l in result["lines"]))
        split = self.invoke("fi", "8")["lines"]
        self.assertEqual([l["runs"][0]["glyphs"][0]["index"] for l in split], [4, 5])
        self.assertTrue(self.invoke("A", "1")["lines"][0]["overflow"])

    def test_unicode_lines_and_bidi(self):
        marks = self.invoke("A\u0301A", "10")["lines"]
        self.assertEqual([l["bytes"] for l in marks], [[0, 3], [3, 4]])
        arabic = self.invoke("ببب", "10", "ar")["lines"]
        self.assertEqual(
            [l["runs"][0]["glyphs"][0]["index"] for l in arabic], [9, 10, 11]
        )
        cjk = self.invoke("一二一", "10", "ja")
        self.assertEqual(cjk["line_breaks"], [0, 3, 6, 9])
        self.assertEqual(len(cjk["lines"]), 3)
        mixed = self.invoke("Aب A", "20")["lines"]
        self.assertEqual(mixed[0]["runs"][-1]["level"], 0)
        self.assertEqual(mixed[0]["runs"][-1]["glyphs"], [])
        rtl = self.invoke("ب Aب", "10", "ar")["lines"]
        self.assertEqual(rtl[1]["runs"][0]["level"], 2)
        self.assertEqual(self.invoke("")["lines"][0]["advance"], 0)

    def test_failures_have_no_partial_output(self):
        for width in ["0", "-1", "32768", "10.5", "10x"]:
            self.assertIn("Wrap width", self.invoke("A", width, success=False))
        self.assertIn(
            "Language is absent", self.invoke("A", language="zz", success=False)
        )
        for text, diagnostic in [
            ("A\n", "separator"),
            (b"\xff", "invalid UTF-8"),
            ("B", "missing glyph"),
        ]:
            self.assertIn(diagnostic, self.invoke(text, success=False))


if __name__ == "__main__":
    PROBE = Path(sys.argv.pop(1)).resolve()
    DATA = Path(sys.argv.pop(1)).resolve()
    unittest.main()
