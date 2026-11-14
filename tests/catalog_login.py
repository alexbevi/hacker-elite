# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from login_fixture import login_dataset

FIXTURES = Path(__file__).parent / "fixtures"


def custom_pack(root):
    manifest, catalog = translation_fixture(
        root,
        namespace="org.hackerelite.base",
        locale="en",
        messages={
            "login.new-user.label": message("Player-defined entry"),
            "login.panel.heading": message("Custom authorization"),
            "login.help.body": message("A\r\n\nV\u2028A\u2029"),
        },
        replaces=["login.new-user.label", "login.help.body", "login.panel.heading"],
    )
    manifest["dependencies"]["org.hackerelite.base"] = "0.125.0"
    write_json(root / "manifest.json", manifest)
    return catalog


class CatalogLogin(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite catalog login ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.pack = self.root / "base pack"
        shutil.copytree(PACK, self.pack)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.command = [
            APP,
            "--smoke-test",
            "--login-preview",
            "macos",
            str(self.root),
            DATA,
            str(self.pack),
        ]

    def invoke(self, *options):
        return subprocess.run(
            [*self.command, *map(str, options)],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=20,
        )

    def accepted(self, *options):
        result = self.invoke(*options)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_default_pseudo_fallback_and_custom_close(self):
        self.accepted()
        self.accepted("--localized")
        self.accepted("--locale", "fr")
        fallback = FIXTURES / "pseudo-fallback.ttf"
        self.accepted("--locale", "en-xa", "--fallback", fallback)
        custom = self.root / "custom pack"
        custom_pack(custom)
        self.accepted("--pack", custom)
        self.accepted("--pack", custom, "--locale", "fr")

    def test_missing_coverage_and_unfittable_translation_fail_before_video(self):
        result = self.invoke("--locale", "en-xa")
        self.assertEqual(result.returncode, 1)
        self.assertIn("login.new-user.label", result.stderr)
        custom = self.root / "custom"
        catalog = custom_pack(custom)
        catalog["messages"]["login.new-user.label"]["text"] = "A" * 1000
        write_json(custom / "locales/en.json", catalog)
        result = self.invoke("--pack", custom)
        self.assertEqual(result.returncode, 1)
        self.assertIn("login.new-user.label: text/ink does not fit", result.stderr)
        catalog["messages"]["login.new-user.label"]["text"] = "A"
        catalog["messages"]["login.help.body"]["text"] = "\n" * 128
        write_json(custom / "locales/en.json", catalog)
        result = self.invoke("--pack", custom)
        self.assertEqual(result.returncode, 1)
        self.assertIn("128 hard lines", result.stderr)
        catalog["messages"]["login.help.body"]["text"] = "A\tV"
        write_json(custom / "locales/en.json", catalog)
        result = self.invoke("--pack", custom)
        self.assertEqual(result.returncode, 1)
        self.assertIn("login.help.body", result.stderr)

    def test_invalid_options_assets_and_old_text_file(self):
        for options in [
            ("--locale",),
            ("--locale", "en", "--locale", "fr"),
            ("--unknown", "x"),
            ("--locale", "en_US"),
            ("--fallback", self.root / "absent.ttf"),
        ]:
            self.assertEqual(self.invoke(*options).returncode, 1)
        result = subprocess.run(
            self.command[:-2] + ["old text file.txt"], capture_output=True, timeout=20
        )
        self.assertEqual(result.returncode, 2)
        graphics = self.root / "graphics"
        graphics.mkdir()
        theme = graphics / "theme.txt"
        theme.write_text("broken", encoding="utf-8")
        result = self.invoke()
        self.assertEqual(result.returncode, 1)
        self.assertIn("graphics/theme.txt", result.stderr)
        theme.unlink()
        (self.root / "fonts").mkdir()
        (self.root / "fonts" / "dungeon.ttf").write_bytes(b"broken")
        result = self.invoke()
        self.assertEqual(result.returncode, 1)
        self.assertIn("font", result.stderr.lower())
        (self.root / "fonts" / "dungeon.ttf").unlink()
        (graphics / "mainmenu").mkdir()
        (graphics / "mainmenu" / "uplinklogo.tif").write_bytes(b"broken")
        result = self.invoke()
        self.assertEqual(result.returncode, 1)
        self.assertIn("graphics/mainmenu/uplinklogo.tif", result.stderr)


if __name__ == "__main__":
    APP, DATA, PACK = (str(Path(sys.argv.pop(1)).resolve()) for _ in range(3))
    if sys.argv[1:2] == ["--render"]:
        executable = Path(sys.argv[2]).resolve()
        with tempfile.TemporaryDirectory(
            prefix="hacker élite catalog render "
        ) as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            custom = root / "custom"
            custom_pack(custom)
            subprocess.run(
                [
                    str(executable),
                    str(root),
                    "macos",
                    DATA,
                    PACK,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                    str(custom),
                ],
                check=True,
                timeout=30,
            )
    else:
        unittest.main()
