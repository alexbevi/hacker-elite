# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from login_fixture import login_dataset
from login_help_fixture import custom_help

FIXTURES = Path(__file__).parent / "fixtures"
REMINDER = """local shown = false
return {activate=function()
  if shown then host.request_close()
  else host.show_message("org.example.exit:exit.title", "org.example.exit:exit.body"); shown=true end
  return nil
end}"""


def custom_exit(root, source, feature=True):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/exit.lua").write_text(source, encoding="utf-8")
    manifest = {
        "format_version": 1,
        "requires": ["catalogs-v1", "behaviors-v1"]
        + (["login-exit-v1"] if feature else []),
        "id": "org.example.exit",
        "version": "1.0.0",
        "title": "Original Exit fixture",
        "default_locale": "en",
        "catalogs": {"en": "locales/en.json"},
        "dependencies": {"org.hackerelite.base": "0.49.0"},
        "script_api": 1,
        "lua": "5.5",
        "behaviors": {
            "custom.exit": {
                "script": "scripts/exit.lua",
                "exports": {
                    "activate": {
                        "function": "activate",
                        "arguments": [],
                        "result": "nil",
                    }
                },
                "state_schema": None,
            }
        },
        "replacements": {"org.hackerelite.base:login.exit": "custom.exit"},
        "provenance": {
            "author": "Hacker Elite contributors",
            "source": "Original test",
            "license": "GPL-3.0-or-later",
        },
    }
    write_json(root / "manifest.json", manifest)
    write_json(
        root / "locales/en.json",
        {
            "format_version": 1,
            "locale": "en",
            "messages": {
                "exit.title": message("A\u0301V"),
                "exit.body": message("A\u0301V"),
            },
        },
    )
    return manifest


VARIANTS = {
    "message": REMINDER,
    "silent": "return {activate=function() return nil end}",
    "after-close": "return {activate=function() host.request_close(); error('after request') end}",
    "after-message": 'return {activate=function() host.show_message("org.example.exit:exit.title","org.example.exit:exit.body"); error("after message") end}',
    "duplicate": "return {activate=function() host.request_close(); host.request_close() end}",
    "module": "host.request_close(); return {activate=function() return nil end}",
    "loop": "return {activate=function() host.request_close(); while true do end end}",
    "foreign": 'return {activate=function() host.show_message("org.example.other:title","org.example.other:body") end}',
    "missing": 'return {activate=function() host.show_message("org.example.exit:missing","org.example.exit:exit.body") end}',
    "wrong": "return {activate=function() host.request_close(); return nil end}",
}


class ExitWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite Exit ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        custom_help(self.root / "quiet", "return {start=function() return nil end}")

    def invoke(self, source=None, feature=True, locale="en"):
        enabled = []
        if source is not None:
            custom_exit(self.root / "custom", source, feature)
            enabled = ["--pack", str(self.root / "custom")]
        return subprocess.run(
            [
                APP,
                "--smoke-test",
                "--login",
                "macos",
                str(self.root),
                DATA,
                BASE,
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
                "--pack",
                str(self.root / "quiet"),
                *enabled,
                "--locale",
                locale,
            ],
            cwd=self.root,
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=30,
        )

    def test_base_exit_stops_before_next_queued_release(self):
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")

    def test_custom_message_completes_before_window_close(self):
        result = self.invoke(REMINDER)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_suppression_does_not_fall_back_to_base_exit(self):
        result = self.invoke(
            "local n=0; return {activate=function() n=n+1; if n==2 then error('second activation') end; return nil end}"
        )
        self.assertEqual(result.returncode, 1)
        self.assertIn("second activation", result.stderr)

    def test_failed_request_does_not_publish_close(self):
        result = self.invoke(VARIANTS["after-close"])
        self.assertEqual(result.returncode, 1)
        self.assertIn("after request", result.stderr)

    def test_missing_capability_fails_before_dispatch(self):
        result = self.invoke(VARIANTS["wrong"], False)
        self.assertEqual(result.returncode, 1)
        self.assertIn("login-exit-v1", result.stderr)

    def test_runtime_error_feedback_supports_pseudo_locale(self):
        result = self.invoke(VARIANTS["after-close"], locale="en-xa")
        self.assertEqual(result.returncode, 1)
        self.assertIn("after request", result.stderr)
        self.assertEqual(result.stderr.count("Hacker Elite:"), 1)


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        binary = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite Exit contract "
        ) as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            for name, source in VARIANTS.items():
                custom_exit(root / name, source, name != "wrong")
            env = os.environ.copy()
            if "--native" in sys.argv:
                env.pop("SDL_VIDEO_DRIVER", None)
                env.pop("SDL_RENDER_DRIVER", None)
            subprocess.run(
                [binary, str(root), DATA, BASE, str(FIXTURES / "pseudo-fallback.ttf")],
                cwd=root,
                env=env,
                check=True,
                timeout=75,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
