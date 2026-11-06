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
CUSTOM = """local shown=false; return {select=function(name)
 if shown then host.animate_fields(name .. "-custom", "CUSTOM", 30)
 else host.show_message("org.example.roster:title","org.example.roster:body"); shown=true end
 return nil end}"""
VARIANTS = {
    "custom": CUSTOM,
    "silent": "return {select=function(name) return nil end}",
    "after-fields": 'return {select=function(name) host.animate_fields(name,"X",50); error("after fields") end}',
    "after-message": 'return {select=function(name) host.show_message("org.example.roster:title","org.example.roster:body"); error("after message") end}',
    "duplicate": 'return {select=function(name) host.animate_fields(name,"X",50); host.animate_fields(name,"Y",50); return nil end}',
    "wrong-result": 'return {select=function(name) host.animate_fields(name,"X",50); return true end}',
    "bad-field": 'return {select=function(name) host.animate_fields(name,"bad\\n",50); return nil end}',
    "bad-pace": 'return {select=function(name) host.animate_fields(name,"X",-1); return nil end}',
    "foreign": 'return {select=function(name) host.show_message("org.example.other:title","org.example.other:body"); return nil end}',
    "loop": 'return {select=function(name) host.animate_fields(name,"X",50); while true do end end}',
    "module": 'host.animate_fields("name","X",50); return {select=function(name) return nil end}',
    "missing-feature": "return {select=function(name) return nil end}",
    "echo": "return {select=function(name) error(name) end}",
    "retained": 'local n=0; return {select=function(name) n=n+1; if n==1 then host.animate_fields(name,"CUSTOM",50) elseif n==3 then host.animate_fields("bad","bad",50); error("later call") end; return nil end}',
}


def custom(root, source, feature=True):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/select.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "behaviors-v1"]
            + (["login-roster-v1"] if feature else []),
            "id": "org.example.roster",
            "version": "1.0.0",
            "title": "Original roster fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json"},
            "dependencies": {"org.hackerelite.base": "0.50.0"},
            "script_api": 1,
            "lua": "5.5",
            "behaviors": {
                "selection": {
                    "script": "scripts/select.lua",
                    "exports": {
                        "select": {
                            "function": "select",
                            "arguments": ["string"],
                            "result": "nil",
                        }
                    },
                    "state_schema": None,
                }
            },
            "replacements": {"org.hackerelite.base:login.select-agent": "selection"},
            "provenance": {
                "author": "Hacker Elite contributors",
                "source": "Original test",
                "license": "GPL-3.0-or-later",
            },
        },
    )
    write_json(
        root / "locales/en.json",
        {
            "format_version": 1,
            "locale": "en",
            "messages": {"title": message("A\u0301V"), "body": message("A\u0301V")},
        },
    )


class RosterWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite roster ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.active = self.root / "active"
        self.active.mkdir()
        (self.active / "Agent.usr").write_bytes(b"opaque original profile\x00\xff")
        custom_help(self.root / "quiet", "return {start=function() return nil end}")

    def invoke(
        self, source=None, directory=None, extra=(), mode="--login", locale="en"
    ):
        enabled = []
        if source is not None:
            custom(self.root / "custom", source)
            enabled = ["--pack", str(self.root / "custom")]
        return subprocess.run(
            [
                APP,
                "--smoke-test",
                mode,
                "macos",
                str(self.root),
                DATA,
                BASE,
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
                "--pack",
                str(self.root / "quiet"),
                *(["--startup", "login"] if mode == "--login" else []),
                "--profiles",
                str(directory if directory is not None else self.active),
                *enabled,
                "--locale",
                locale,
                *extra,
            ],
            cwd=self.root,
            check=False,
            capture_output=True,
            encoding="utf-8",
            timeout=40,
        )

    def test_default_selection_then_exit_leaves_profile_opaque(self):
        before = (self.active / "Agent.usr").read_bytes()
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual((self.active / "Agent.usr").read_bytes(), before)
        self.assertEqual([path.name for path in self.active.iterdir()], ["Agent.usr"])

    def test_custom_message_selection_presents_and_closes(self):
        result = self.invoke(CUSTOM)
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_custom_suppression_does_not_require_default_animation(self):
        result = self.invoke(VARIANTS["silent"])
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_error_echo_is_not_logged_or_used_as_feedback(self):
        (self.active / "Agent.usr").rename(self.active / "roster-secret.usr")
        result = self.invoke(VARIANTS["echo"])
        self.assertEqual(result.returncode, 1)
        self.assertIn("org.example.roster:selection", result.stderr)
        self.assertNotIn("roster-secret", result.stderr)
        self.assertEqual(result.stderr.count("Hacker Elite:"), 1)

    def test_missing_directory_has_pseudo_locale_feedback(self):
        result = self.invoke(directory=self.root / "absent", locale="en-xa")
        self.assertEqual(result.returncode, 1)
        self.assertIn("Roster unavailable", result.stderr)
        self.assertFalse((self.root / "absent").exists())

    def test_static_preview_rejects_profiles_option(self):
        result = self.invoke(mode="--login-preview")
        self.assertEqual(result.returncode, 1)
        self.assertIn("Live login accepts one --profiles", result.stderr)

    def test_duplicate_profiles_option_is_rejected(self):
        result = self.invoke(extra=("--profiles", str(self.active)))
        self.assertEqual(result.returncode, 1)
        self.assertIn("Live login accepts one --profiles", result.stderr)


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        binary = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite roster contract "
        ) as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            for name, source in VARIANTS.items():
                custom(root / name, source, name != "missing-feature")
            env = os.environ.copy()
            if "--native" in sys.argv:
                env.pop("SDL_VIDEO_DRIVER", None)
                env.pop("SDL_RENDER_DRIVER", None)
            subprocess.run(
                [binary, str(root), DATA, BASE, str(FIXTURES / "pseudo-fallback.ttf")],
                cwd=root,
                env=env,
                check=True,
                timeout=90,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
