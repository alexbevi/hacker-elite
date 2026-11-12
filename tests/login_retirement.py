# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from login_fixture import login_dataset
from login_text_fixture import quiet_help

FIXTURES = Path(__file__).parent / "fixtures"


def retired_retirement(root, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.retirement"
    manifest["dependencies"] = {"org.hackerelite.base": "0.113.0"}
    if feature:
        manifest["requires"].append("login-retirement-v1")
    manifest["behaviors"] = {"old.retirement": {
        "script": "scripts/flow.lua", "state_schema": None,
        "exports": {operation: {"function": operation, "arguments": ["string"], "result": "nil"}
                    for operation in ["activate", "confirm"]},
    }}
    manifest["replacements"] = {"org.hackerelite.base:login.retire-agent": "old.retirement"}
    (root / "scripts/flow.lua").write_text(
        "return {activate=function() return nil end, confirm=function() return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


def translation(root):
    root.mkdir()
    manifest, _, _ = catalog_fixture(root)
    manifest.update({"id": "org.example.retirement-text", "requires": ["catalogs-v1", "translations-v1", "messageformat-v1"],
                     "default_locale": None, "catalogs": {}, "dependencies": {"org.hackerelite.base": "0.113.0"},
                     "translations": [{"namespace": "org.hackerelite.base", "locale": "fr", "path": "locales/fr.json", "replaces": []}]})
    write_json(root / "manifest.json", manifest)
    write_json(root / "locales/fr.json", {"format_version": 1, "locale": "fr", "messages": {
        "login.retire.title": message("Retirer"),
        "login.retire.confirm": {"format": "icu-mf1", "text": "Retirer {agent} ?", "arguments": {"agent": "string"}, "context": "Synthetic confirmation translation."},
        "login.retire.impossible": {"format": "icu-mf1", "text": "Agent absent : {agent}.", "arguments": {"agent": "string"}, "context": "Synthetic rejection translation."},
    }})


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
        quiet_help(self.root / "quiet")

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

    def test_retired_feature_and_target_reject(self):
        for name, feature, expected in [("feature", True, "login-retirement-v1"), ("target", False, "login.retire-agent")]:
            path = self.root / name
            retired_retirement(path, feature)
            result = self.invoke(["--pack", str(path)])
            self.assertEqual(result.returncode, 1)
            self.assertIn(expected, result.stderr)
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
            missing = root / "missing-catalogs"
            missing.mkdir()
            catalog_fixture(missing)
            retired_retirement(root / "retired-feature", True)
            retired_retirement(root / "retired-target")
            translation(root / "translation")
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
