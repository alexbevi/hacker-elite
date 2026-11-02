# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import zlib

from archive_probe import archive
from font_fixture import font_bytes
from resources_probe import NAMES


class FontProbe(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite fonts ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.path = self.root / "rectangles.ttf"
        self.path.write_bytes(font_bytes())

    def invoke(self, *arguments):
        return subprocess.run(
            [PROBE, *map(str, arguments)],
            cwd=self.root,
            capture_output=True,
            text=True,
            timeout=10,
        )

    def test_bounds_kerning_baseline_and_monochrome_pixels(self):
        result = self.invoke(self.path, 12, "4156")
        self.assertEqual(result.returncode, 0, result.stderr)
        lines = result.stdout.splitlines()
        values = dict(
            line.split("=", 1) for line in lines if not line.startswith("glyph=")
        )
        self.assertEqual(
            values,
            {
                "points": "12",
                "dpi": "96",
                "ppem": "16,16",
                "metrics": "16,-4,24",
                "bounds": "-2,-4,18,12",
                "width": "20",
                "advance": "19",
            },
        )
        self.assertIn(
            f"glyph=65,2,-2,-11,10,12,{zlib.crc32(bytes([255]) * 120):08x},-2,0,8,12,10,-1",
            lines,
        )
        self.assertIn(
            f"glyph=86,3,10,-11,8,16,{zlib.crc32(bytes([255]) * 128):08x},1,-4,9,12,10,0",
            lines,
        )

    def test_original_font_sizes_and_missing_glyph(self):
        for points, ppem in [(7, 9), (8, 11), (12, 16)]:
            result = self.invoke(self.path, points, "ff")
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn(f"ppem={ppem},{ppem}", result.stdout)
            self.assertIn("glyph=255,0,", result.stdout)

    def test_empty_nul_and_invalid_inputs(self):
        for text in ["", "00", "004156"]:
            result = self.invoke(self.path, 12, text)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("width=0\nadvance=0\n", result.stdout)
            self.assertNotIn("glyph=", result.stdout)
        for points, text in [
            (0, "41"),
            (257, "41"),
            ("12x", "41"),
            (12, "4"),
            (12, "xx"),
        ]:
            self.assertNotEqual(self.invoke(self.path, points, text).returncode, 0)
        self.path.write_bytes(b"invalid")
        self.assertNotEqual(self.invoke(self.path, 12, "41").returncode, 0)

    def test_dataset_mount_and_caller_lifetimes(self):
        for name in NAMES[:6]:
            (self.root / name).write_bytes(archive([]))
        (self.root / "fonts.dat").write_bytes(
            archive([("fonts/dungeon.ttf", self.path.read_bytes())])
        )
        expected = self.invoke(self.path, 12, "4156")
        result = self.invoke("--dataset", "macos", self.root, 12, "4156")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, expected.stdout)
        if CONTRACT:
            result = subprocess.run(
                [CONTRACT, str(self.path)],
                cwd=self.root,
                capture_output=True,
                text=True,
                timeout=10,
            )
            self.assertEqual(result.returncode, 0, result.stderr)


if __name__ == "__main__":
    PROBE = str(Path(sys.argv.pop(1)).resolve())
    CONTRACT = str(Path(sys.argv.pop(1)).resolve()) if len(sys.argv) > 1 else None
    unittest.main()
