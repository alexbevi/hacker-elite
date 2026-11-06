# SPDX-License-Identifier: GPL-3.0-or-later

import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from login_fixture import login_dataset
from login_help_fixture import custom_help

FIXTURES = Path(__file__).parent / "fixtures"
ACTIVATE = """function(name) host.show_confirmation("org.hackerelite.base:login.retire.title",
 "org.hackerelite.base:login.retire.confirm",name); return nil end"""
VARIANTS = {
    "silent": "return {activate=function() return nil end,confirm=function() return nil end}",
    "custom": """local n=0; return {
 activate=function(name) n=n+1; host.show_confirmation("org.example.retirement:title","org.example.retirement:body",name); return nil end,
 confirm=function(name) host.show_prompt("org.example.retirement:title","org.example.retirement:body",name .. n); return nil end}""",
    "foreign": 'return {activate=function(name) host.show_confirmation("org.hackerelite.base:login.retire.title","org.example.other:body",name); return nil end,confirm=function() return nil end}',
    "module": 'host.agent_exists("Agent"); return {activate=function() return nil end,confirm=function() return nil end}',
    "missing-feature": "return {activate=function() return nil end,confirm=function() return nil end}",
    "after-dialog": 'return {activate=function(name) host.show_confirmation("org.hackerelite.base:login.retire.title","org.hackerelite.base:login.retire.confirm",name); error("after dialog") end,confirm=function() return nil end}',
    "direct": "return {activate=function(name) host.retire_agent(name); host.refresh_roster(); return nil end,confirm=function() return nil end}",
}
for name, confirm in {
    "after-retire": "host.retire_agent(name); host.refresh_roster(); error(name)",
    "wrong-result": "host.retire_agent(name); host.refresh_roster(); return true",
    "duplicate": "host.retire_agent(name); host.retire_agent(name); return nil",
    "refresh-order": "host.refresh_roster(); host.retire_agent(name); return nil",
    "duplicate-refresh": "host.retire_agent(name); host.refresh_roster(); host.refresh_roster(); return nil",
    "mix": 'host.retire_agent(name); host.show_message("org.example.retirement:title","org.example.retirement:note"); return nil',
    "loop": "host.retire_agent(name); host.refresh_roster(); while true do end",
    "redirect": 'host.retire_agent("Second"); host.refresh_roster(); return nil',
}.items():
    VARIANTS[name] = (
        "return {activate=" + ACTIVATE + ",confirm=function(name) " + confirm + " end}"
    )


def custom(root, source, feature=True):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/retire.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "messageformat-v1", "behaviors-v1"]
            + (["login-retirement-v1"] if feature else []),
            "id": "org.example.retirement",
            "version": "1.0.0",
            "title": "Original retirement fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json"},
            "dependencies": {"org.hackerelite.base": "0.55.0"},
            "script_api": 1,
            "lua": "5.5",
            "behaviors": {
                "retire": {
                    "script": "scripts/retire.lua",
                    "exports": {
                        operation: {
                            "function": operation,
                            "arguments": ["string"],
                            "result": "nil",
                        }
                        for operation in ["activate", "confirm"]
                    },
                    "state_schema": None,
                }
            },
            "replacements": {"org.hackerelite.base:login.retire-agent": "retire"},
            "provenance": {
                "author": "Hacker Elite contributors",
                "source": "Original synthetic test",
                "license": "GPL-3.0-or-later",
            },
        },
    )
    write_json(
        root / "locales/en.json",
        {
            "format_version": 1,
            "locale": "en",
            "messages": {
                "title": message("Custom"),
                "note": message("Preserved"),
                "body": {
                    "format": "icu-mf1",
                    "text": "Custom {agent}",
                    "arguments": {"agent": "string"},
                    "context": "Original fixture with a literal Name.",
                },
            },
        },
    )


class RetirementWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite retirement app ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.active, self.retired = self.root / "active", self.root / "retired"
        self.active.mkdir()
        self.retired.mkdir()
        (self.active / "Agent.usr").write_bytes(b"opaque\x00\xff")
        custom_help(self.root / "quiet", "return {start=function() return nil end}")

    def invoke(self, extra=(), profiles=True, mode="--login"):
        return subprocess.run(
            [
                APP,
                "--smoke-test",
                mode,
                "macos",
                str(self.root),
                DATA,
                BASE,
                "--pack",
                str(self.root / "quiet"),
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
                *(["--startup", "login"] if mode == "--login" else []),
                *(["--profiles", str(self.active)] if profiles else []),
                *extra,
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=40,
            check=False,
        )

    def test_configured_smoke_never_automatically_retires_profiles(self):
        result = self.invoke(["--retired-profiles", str(self.retired)])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual((self.active / "Agent.usr").read_bytes(), b"opaque\x00\xff")
        self.assertEqual(list(self.retired.iterdir()), [])

    def test_incompatible_selected_provider_is_identified_at_startup(self):
        custom(self.root / "custom", VARIANTS["missing-feature"], feature=False)
        result = self.invoke(["--pack", str(self.root / "custom")])
        self.assertEqual(result.returncode, 1)
        self.assertIn("org.example.retirement:retire", result.stderr)
        self.assertIn("scripts/retire.lua", result.stderr)
        self.assertIn("login-retirement-v1", result.stderr)
        self.assertEqual((self.active / "Agent.usr").read_bytes(), b"opaque\x00\xff")

    def test_retired_directory_requires_explicit_active_selection(self):
        result = self.invoke(["--retired-profiles", str(self.retired)], profiles=False)
        self.assertEqual(result.returncode, 1)
        self.assertIn("--retired-profiles requires --profiles", result.stderr)

    def test_directory_options_can_be_supplied_in_either_order(self):
        result = self.invoke(
            ["--retired-profiles", str(self.retired), "--profiles", str(self.active)],
            profiles=False,
        )
        self.assertEqual(result.returncode, 0, result.stderr)

    def test_smoke_does_not_create_selected_missing_retired_directory(self):
        absent = self.root / "absent"
        result = self.invoke(["--retired-profiles", str(absent)])
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertFalse(absent.exists())

    def test_duplicate_retired_selection_is_rejected(self):
        result = self.invoke(["--retired-profiles", str(self.retired)] * 2)
        self.assertEqual(result.returncode, 1)
        self.assertIn("one --retired-profiles", result.stderr)

    def test_static_preview_rejects_retirement_selection(self):
        result = self.invoke(
            ["--retired-profiles", str(self.retired)],
            profiles=False,
            mode="--login-preview",
        )
        self.assertEqual(result.returncode, 1)
        self.assertIn("one --retired-profiles", result.stderr)


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        binary = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite retirement UI "
        ) as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            (root / "active").mkdir()
            (root / "retired").mkdir()
            for name, source in VARIANTS.items():
                custom(root / name, source, name != "missing-feature")
            shutil.copytree(
                Path(__file__).parents[1] / "examples/packs/org.example.retirement",
                root / "example",
            )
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
