# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from archive_probe import archive
from resources_probe import NAMES
from tiff_probe import tiff


class Preview(unittest.TestCase):
    def test_window_upload_and_close_without_retail_assets(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite preview ") as temporary:
            root = Path(temporary)
            for name in NAMES[:6]:
                (root / name).write_bytes(archive([]))
            image = tiff(2, 2, 3, bytes([255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255]))
            (root / "data.dat").write_bytes(archive([("graphics/test.tif", image)]))
            command = [APP, "--smoke-test", "--preview", "macos", str(root), "GRAPHICS\\TEST.TIF"]
            result = subprocess.run(command, cwd=root, capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            transformed = [APP, "--smoke-test", "--blend", "--scale", "4", "3", "--alpha", "0.85", *command[2:]]
            result = subprocess.run(transformed, cwd=root, capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 0, result.stderr)
            for invalid in [[APP, "--alpha", "0.5"], [APP, "--scale"], [APP, "--blend"]]:
                result = subprocess.run(invalid, cwd=root, capture_output=True, text=True, timeout=10)
                self.assertNotEqual(result.returncode, 0)
            (root / "data.dat").write_bytes(archive([("graphics/test.tif", b"broken")]))
            result = subprocess.run(command, cwd=root, capture_output=True, text=True, timeout=10)
            self.assertEqual(result.returncode, 1)
            self.assertIn("TEST.TIF", result.stderr)
            self.assertIn("TIFF", result.stderr)


if __name__ == "__main__":
    APP = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
