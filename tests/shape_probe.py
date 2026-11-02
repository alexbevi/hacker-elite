# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

FONT = Path(__file__).resolve().parent / "fixtures/shaping.ttf"


class ShapeProbe(unittest.TestCase):
    def invoke(self, text, direction="ltr", script="Latn", language="en", success=True):
        with tempfile.TemporaryDirectory(prefix="hacker élite shaping ") as directory:
            path = Path(directory) / "text.txt"
            path.write_bytes(text.encode("utf-8") if isinstance(text, str) else text)
            result = subprocess.run(
                [str(PROBE), str(FONT), "12", direction, script, language, str(path)],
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

    def test_ligature_position_and_indexed_bitmap(self):
        result = self.invoke("fi")
        self.assertEqual(result["ppem"], [16, 16])
        self.assertEqual(result["advance"], [640, 0])
        self.assertEqual(len(result["glyphs"]), 1)
        glyph = result["glyphs"][0]
        self.assertEqual(
            (glyph["index"], glyph["cluster"], glyph["bitmap"]), (6, 0, [0, 12, 7, 12])
        )
        self.assertEqual(glyph["mask_crc32"], zlib.crc32(bytes([255]) * 84))
        self.assertEqual(self.invoke("AV")["advance"], [1216, 0])
        self.assertEqual(self.invoke(" ")["advance"], [256, 0])
        self.assertEqual(self.invoke("i", language="tr")["glyphs"][0]["index"], 3)

    def test_marks_and_rtl_contextual_forms(self):
        glyphs = self.invoke("A\u0301")["glyphs"]
        self.assertEqual([g["cluster"] for g in glyphs], [0, 0])
        self.assertEqual(glyphs[1]["offset"], [-384, 768])
        rtl = self.invoke("ببب", "rtl", "Arab", "ar")
        self.assertEqual([g["index"] for g in rtl["glyphs"]], [11, 10, 9])
        self.assertEqual([g["cluster"] for g in rtl["glyphs"]], [4, 2, 0])
        self.assertEqual(self.invoke("")["glyphs"], [])

    def test_coverage_encoding_and_run_preconditions(self):
        for text, diagnostic in [
            (b"\xff", "invalid UTF-8"),
            (b"A\0", "without NUL"),
            ("B", "missing glyph"),
            ("AΑ", "another script"),
            ("A\t", "line separator"),
            ("A\u202b", "bidi controls"),
        ]:
            self.assertIn(diagnostic, self.invoke(text, success=False))
        self.assertIn("script tag", self.invoke("A", script="latn", success=False))
        self.assertIn("language tag", self.invoke("A", language="en_US", success=False))


if __name__ == "__main__":
    PROBE = Path(sys.argv.pop(1)).resolve()
    unittest.main()
