# SPDX-License-Identifier: GPL-3.0-or-later

import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

from catalog_fixture import write_json
from login_fixture import login_dataset
from login_help_fixture import custom_help

FIXTURES = Path(__file__).parent / "fixtures"


class LoginHelp(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite live help ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.base = self.root / "base"
        shutil.copytree(PACK, self.base)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.custom = self.root / "custom"
        self.manifest = custom_help(self.custom)

    def invoke(self, custom=False, *options):
        return subprocess.run(
            [
                APP,
                "--smoke-test",
                "--login",
                "macos",
                str(self.root),
                DATA,
                str(self.base),
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
                *(["--pack", str(self.custom)] if custom else []),
                *map(str, options),
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=40,
        )

    def test_live_requires_state_images_but_preview_needs_only_normal(self):
        login_dataset(
            self.root,
            (FIXTURES / "pseudo-primary.ttf").read_bytes(),
            pointer_images=False,
        )
        result = self.invoke()
        self.assertEqual(result.returncode, 1)
        self.assertIn("graphics/mainmenu/newgame_h.tif", result.stderr)
        result = subprocess.run(
            [
                APP,
                "--smoke-test",
                "--login-preview",
                "macos",
                str(self.root),
                DATA,
                str(self.base),
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=20,
        )
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_default_custom_and_pseudo_present_complete_and_close(self):
        for custom, options in [
            (False, []),
            (True, []),
            (
                False,
                ["--locale", "en-xa", "--fallback", FIXTURES / "pseudo-fallback.ttf"],
            ),
        ]:
            result = self.invoke(custom, *options)
            self.assertEqual(result.returncode, 0, result.stderr)

    def test_bad_custom_policy_never_uses_default(self):
        for source, expected in [
            ("return {start=function() error('custom failure') end}", "custom failure"),
            (
                "return {start=function() host.reveal_caption('org.example.help:help.body',1); error('after request') end}",
                "after request",
            ),
            (
                "return {start=function() host.reveal_caption('org.example.help:absent',1) end}",
                "missing",
            ),
            (
                "return {start=function() host.reveal_caption('org.example.help:help.body',-1) end}",
                "pace",
            ),
            (
                "return {start=function() host.reveal_caption('org.example.help:help.body',1); host.reveal_caption('org.example.help:help.body',1) end}",
                "at most one",
            ),
            (
                "return {start=function() host.reveal_caption('org.example.help:help.body',2147483647) end}",
                "duration",
            ),
            ("while true do end", "instruction limit"),
            ("return {start=function() return 1 end}", "result kind"),
        ]:
            (self.custom / "scripts/help.lua").write_bytes(source.encode())
            result = self.invoke(True)
            self.assertEqual(result.returncode, 1, result.stdout)
            self.assertIn(expected, result.stderr)
            self.assertIn("org.example.help:custom.help", result.stderr)
        self.manifest["requires"].remove("login-help-v1")
        write_json(self.custom / "manifest.json", self.manifest)
        result = self.invoke(True)
        self.assertEqual(result.returncode, 1)
        self.assertIn("login-help-v1", result.stderr)


if __name__ == "__main__":
    APP, DATA, PACK = (str(Path(sys.argv.pop(1)).resolve()) for _ in range(3))
    if sys.argv[1:2] == ["--contract"]:
        executable = str(Path(sys.argv[2]).resolve())
        native = sys.argv[3:4] == ["--native"]
        with tempfile.TemporaryDirectory(
            prefix="hacker élite help frames "
        ) as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            custom_help(root / "custom")
            custom_help(root / "silent", "return {start=function() return nil end}")
            foreign = custom_help(root / "foreign")
            foreign["id"] = "org.example.foreign"
            foreign["replacements"] = {}
            write_json(root / "foreign/manifest.json", foreign)
            custom_help(
                root / "failure",
                "return {start=function() host.reveal_caption('org.example.help:help.body',1); error('after request') end}",
            )
            env = os.environ.copy()
            if native:
                env.pop("SDL_VIDEO_DRIVER", None)
                env.pop("SDL_RENDER_DRIVER", None)
            subprocess.run(
                [
                    executable,
                    str(root),
                    DATA,
                    PACK,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                check=True,
                timeout=45,
                env=env,
            )
    else:
        unittest.main()
