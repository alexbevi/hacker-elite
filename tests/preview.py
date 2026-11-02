# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from archive_probe import archive
from resources_probe import NAMES
from tiff_probe import tiff
from font_fixture import font_bytes
from login_fixture import login_dataset


class Preview(unittest.TestCase):
    def test_login_composition_and_close_without_retail_assets(self):
        with tempfile.TemporaryDirectory(
            prefix="hacker élite login preview "
        ) as temporary:
            root = Path(temporary)
            text = login_dataset(root)
            command = [
                APP,
                "--smoke-test",
                "--login-preview",
                "macos",
                str(root),
                str(text),
            ]

            def invoke(arguments=command):
                return subprocess.run(
                    arguments, cwd=root, capture_output=True, text=True, timeout=10
                )

            result = invoke()
            self.assertEqual(result.returncode, 0, result.stderr)
            for invalid in [
                b"too few\n",
                b"A\n" * 10,
                b"A\n" * 8 + b"A\0\n",
                b"A" * 65537 + b"\n" * 9,
            ]:
                text.write_bytes(invalid)
                result = invoke()
                self.assertEqual(result.returncode, 1, result.stderr)
                self.assertIn("preview text", result.stderr)
            text.write_bytes(b"A\r\n" * 9)
            self.assertEqual(invoke().returncode, 0)
            self.assertEqual(invoke([APP, "--blend", *command[2:]]).returncode, 2)
            text.write_bytes(b"\n" * 9)
            self.assertEqual(invoke().returncode, 0)
            (root / "graphics").mkdir()
            theme = root / "graphics" / "theme.txt"
            theme.write_text("broken")
            result = invoke()
            self.assertEqual(result.returncode, 1)
            self.assertIn("graphics/theme.txt", result.stderr)
            theme.unlink()
            (root / "fonts.dat").write_bytes(
                archive([("fonts/dungeon.ttf", b"broken")])
            )
            result = invoke()
            self.assertEqual(result.returncode, 1)
            self.assertIn("font", result.stderr.lower())
            (root / "fonts.dat").write_bytes(
                archive([("fonts/dungeon.ttf", font_bytes())])
            )
            (root / "graphics" / "mainmenu").mkdir()
            (root / "graphics" / "mainmenu" / "uplinklogo.tif").write_bytes(b"broken")
            result = invoke()
            self.assertEqual(result.returncode, 1)
            self.assertIn("graphics/mainmenu/uplinklogo.tif", result.stderr)

    def test_text_upload_and_close_without_retail_assets(self):
        with tempfile.TemporaryDirectory(
            prefix="hacker élite text preview "
        ) as temporary:
            root = Path(temporary)
            for name in NAMES[:6]:
                (root / name).write_bytes(archive([]))
            (root / "fonts.dat").write_bytes(
                archive([("fonts/dungeon.ttf", font_bytes())])
            )
            command = [
                APP,
                "--smoke-test",
                "--text-preview",
                "macos",
                str(root),
                "12",
                "41564f41",
            ]
            for text in ["41564f41", "", "41004f"]:
                result = subprocess.run(
                    [*command[:-1], text],
                    cwd=root,
                    capture_output=True,
                    text=True,
                    timeout=10,
                )
                self.assertEqual(result.returncode, 0, result.stderr)
            for invalid in [
                [*command[:-2], "0", "41"],
                [*command[:-1], "4x"],
                [APP, "--blend", *command[2:]],
            ]:
                result = subprocess.run(
                    invalid, cwd=root, capture_output=True, text=True, timeout=10
                )
                self.assertNotEqual(result.returncode, 0)
            (root / "fonts.dat").write_bytes(
                archive([("fonts/dungeon.ttf", b"broken")])
            )
            result = subprocess.run(
                command, cwd=root, capture_output=True, text=True, timeout=10
            )
            self.assertEqual(result.returncode, 1)
            self.assertIn("font", result.stderr.lower())

    def test_window_upload_and_close_without_retail_assets(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite preview ") as temporary:
            root = Path(temporary)
            for name in NAMES[:6]:
                (root / name).write_bytes(archive([]))
            image = tiff(
                2, 2, 3, bytes([255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255])
            )
            (root / "data.dat").write_bytes(archive([("graphics/test.tif", image)]))
            command = [
                APP,
                "--smoke-test",
                "--preview",
                "macos",
                str(root),
                "GRAPHICS\\TEST.TIF",
            ]
            result = subprocess.run(
                command, cwd=root, capture_output=True, text=True, timeout=10
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            transformed = [
                APP,
                "--smoke-test",
                "--blend",
                "--scale",
                "4",
                "3",
                "--alpha",
                "0.85",
                *command[2:],
            ]
            result = subprocess.run(
                transformed, cwd=root, capture_output=True, text=True, timeout=10
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            for invalid in [
                [APP, "--alpha", "0.5"],
                [APP, "--scale"],
                [APP, "--blend"],
            ]:
                result = subprocess.run(
                    invalid, cwd=root, capture_output=True, text=True, timeout=10
                )
                self.assertNotEqual(result.returncode, 0)
            (root / "data.dat").write_bytes(archive([("graphics/test.tif", b"broken")]))
            result = subprocess.run(
                command, cwd=root, capture_output=True, text=True, timeout=10
            )
            self.assertEqual(result.returncode, 1)
            self.assertIn("TEST.TIF", result.stderr)
            self.assertIn("TIFF", result.stderr)


if __name__ == "__main__":
    APP = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
