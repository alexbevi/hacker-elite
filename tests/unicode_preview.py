# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


FIXTURES = Path(__file__).resolve().parent / "fixtures"


class UnicodePreview(unittest.TestCase):
    def invoke(
        self,
        text,
        *,
        width="20",
        base="auto-ltr",
        language="en",
        fallbacks=("fallback.ttf",),
        prefix=(),
    ):
        with tempfile.TemporaryDirectory(
            prefix="hacker élite Unicode window "
        ) as directory:
            source = Path(directory) / "écran.txt"
            source.write_bytes(text.encode("utf-8") if isinstance(text, str) else text)
            arguments = [
                APP,
                "--smoke-test",
                *prefix,
                "--unicode-preview",
                DATA,
                str(FIXTURES / "primary.ttf"),
                "12",
                base,
                language,
                width,
                str(source),
            ]
            for font in fallbacks:
                arguments.extend(["--fallback", str(FIXTURES / font)])
            return subprocess.run(
                arguments, cwd=directory, capture_output=True, text=True, timeout=15
            )

    def test_present_close_without_retail_assets(self):
        for text in ("AΑA", "A\u0301", "بب\u064eب", "fi fi", "", "   "):
            result = self.invoke(text)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout, "")

    def test_invalid_layout_and_coverage(self):
        for text, options, diagnostic in (
            (b"\xc0\xaf", {}, "UTF-8"),
            ("A\nA", {}, "separator"),
            ("A\0", {}, "NUL"),
            ("B", {}, "missing glyph"),
            ("A\u0301", {"fallbacks": ("marks-only.ttf",)}, "missing glyph"),
            ("A", {"width": "0"}, "width"),
            ("A", {"width": "twenty"}, "width"),
            ("A", {"base": "host"}, "direction"),
            ("A", {"language": "fr_FR"}, "locale"),
            ("A", {"fallbacks": ("README.md",)}, "font"),
        ):
            result = self.invoke(text, **options)
            self.assertEqual(result.returncode, 1, result.stderr)
            self.assertIn(diagnostic, result.stderr)
            self.assertEqual(result.stdout, "")

    def test_image_options_do_not_change_text(self):
        for prefix in (("--blend",), ("--scale", "2", "2"), ("--alpha", "0.5")):
            result = self.invoke("A", prefix=prefix)
            self.assertEqual(result.returncode, 2, result.stderr)
            self.assertIn("Usage:", result.stderr)


if __name__ == "__main__":
    APP = str(Path(sys.argv.pop(1)).resolve())
    DATA = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
