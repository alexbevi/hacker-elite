# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

FIXTURES = Path(__file__).resolve().parent / "fixtures"


class FallbackProbe(unittest.TestCase):
    def invoke(
        self,
        text,
        primary="primary.ttf",
        fallbacks=("fallback.ttf",),
        width=None,
        success=True,
    ):
        with tempfile.TemporaryDirectory(prefix="hacker élite fallback ") as directory:
            path = Path(directory) / "text.txt"
            path.write_text(text, encoding="utf-8")
            command = [
                str(PROBE),
                "--wrap" if width else "--paragraph",
                str(DATA),
                str(FIXTURES / primary),
                "12",
                "auto-ltr",
                "en",
            ]
            if width:
                command.append(str(width))
            command.append(str(path))
            for name in fallbacks:
                command.extend(["--fallback", str(FIXTURES / name)])
            result = subprocess.run(
                command,
                cwd=directory,
                capture_output=True,
                encoding="utf-8",
                check=False,
                timeout=10,
            )
        self.assertEqual(result.returncode, 0 if success else 1, result.stderr)
        if success:
            self.assertEqual(result.stderr, "")
            return json.loads(result.stdout)
        self.assertEqual(result.stdout, "")
        return result.stderr

    def test_order_and_whole_graphemes(self):
        result = self.invoke("AΑA")
        self.assertEqual(result["font_count"], 2)
        self.assertEqual([r["font"] for r in result["runs"]], [0, 1, 0])
        self.assertEqual(
            [r["advance"] for r in result["runs"]], [[640, 0], [768, 0], [640, 0]]
        )
        marked = self.invoke("A\u0301")["runs"]
        self.assertEqual(len(marked), 1)
        self.assertEqual(marked[0]["font"], 1)
        self.assertEqual(marked[0]["glyphs"][1]["offset"], [-512, 768])
        third = self.invoke("A\u0301", fallbacks=("marks-only.ttf", "fallback.ttf"))[
            "runs"
        ]
        self.assertEqual(third[0]["font"], 2)
        reversed_order = self.invoke(
            "A", primary="fallback.ttf", fallbacks=("primary.ttf",)
        )
        self.assertEqual(reversed_order["runs"][0]["advance"], [768, 0])

    def test_wrapping_and_substitutions(self):
        lines = self.invoke("ΑΑ", width=20)["lines"]
        self.assertEqual([line["advance"] for line in lines], [768, 768])
        self.assertEqual([line["runs"][0]["font"] for line in lines], [1, 1])
        repaired = self.invoke("fi", primary="broken-liga.ttf")["runs"]
        self.assertEqual(repaired[0]["font"], 1)
        self.assertEqual(repaired[0]["glyphs"][0]["index"], 6)
        arabic = self.invoke("بب\u064eب")["runs"]
        self.assertEqual([r["bytes"][0] for r in arabic], [6, 2, 0])
        self.assertEqual([r["font"] for r in arabic], [0, 1, 0])

    def test_explicit_failures_and_bounds(self):
        self.assertIn(
            "missing glyph",
            self.invoke("A\u0301", fallbacks=("marks-only.ttf",), success=False),
        )
        self.assertIn("missing glyph", self.invoke("B", success=False))
        self.assertIn("missing glyph", self.invoke("Α", fallbacks=(), success=False))
        self.assertIn(
            "1..16", self.invoke("A", fallbacks=("fallback.ttf",) * 16, success=False)
        )
        self.assertIn("font", self.invoke("A", fallbacks=("README.md",), success=False))


if __name__ == "__main__":
    PROBE = Path(sys.argv.pop(1)).resolve()
    DATA = Path(sys.argv.pop(1)).resolve()
    unittest.main()
