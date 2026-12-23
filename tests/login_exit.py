# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from login_fixture import login_dataset, returning_agent_command
from login_text_fixture import help_translation, quiet_help

FIXTURES = Path(__file__).parent / "fixtures"


class ExitWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite Exit ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        quiet_help(self.root / "quiet")
        for name in ["active", "retired", "preferences"]:
            (self.root / name).mkdir()

    def invoke(self, *options, locale="en"):
        env = os.environ.copy()
        if NATIVE:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        return subprocess.run(
            returning_agent_command([
                APP, "--smoke-test", "--login", "macos", str(self.root), DATA, BASE,
                "--profiles", str(self.root / "active"),
                "--retired-profiles", str(self.root / "retired"),
                "--preferences", str(self.root / "preferences"),
                "--fallback", str(FIXTURES / "pseudo-fallback.ttf"),
                "--pack", str(self.root / "quiet"), "--locale", locale,
                *map(str, options),
            ]),
            cwd=self.root, env=env, capture_output=True, encoding="utf-8", timeout=30,
        )

    def test_exit_stops_before_next_queued_release(self):
        preferences = self.root / "preferences"
        returning_agent_command(["--preferences", str(preferences)])
        before = {path.name: path.read_bytes() for path in preferences.iterdir()}
        for locale in ["en", "fr"]:
            result = self.invoke(locale=locale)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
        self.assertEqual({path.name: path.read_bytes() for path in preferences.iterdir()}, before)
        for name in ["active", "retired"]:
            self.assertEqual(list((self.root / name).iterdir()), [])

    def test_window_close_survives_suppressed_or_absent_exit_icon(self):
        for locale in ("en", "fr"):
            result = self.invoke("--pack", FIXTURES / "view-packs/lobby", locale=locale)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")

    def test_translated_exit_labels_do_not_replace_close(self):
        root = self.root / "french"
        manifest, _ = translation_fixture(
            root, identity="org.example.french", namespace="hacker-elite",
            locale="fr", messages={
                "login.exit.label": message("Sortir"),
                "login.exit.tooltip": message("Fermer la fenêtre"),
                "login.help.body": message(""),
            }, replaces=[],
        )
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(root / "manifest.json", manifest)
        result = self.invoke("--pack", root, locale="fr")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")

    def test_retired_feature_and_behavior_reject(self):
        root = self.root / "legacy"
        manifest = help_translation(root, "", "org.example.exit")
        manifest["requires"].append("login-exit-v1")
        write_json(root / "manifest.json", manifest)
        result = self.invoke("--pack", root)
        self.assertEqual(result.returncode, 1)
        self.assertIn("login-exit-v1", result.stderr)
        manifest["requires"].remove("login-exit-v1")
        manifest["requires"].append("behaviors-v1")
        manifest["translations"] = []
        manifest.update(script_api=1, lua="5.5")
        manifest["behaviors"] = {"old.exit": {
            "script": "scripts/exit.lua", "state_schema": None,
            "exports": {"activate": {"function": "activate", "arguments": [], "result": "nil"}},
        }}
        manifest["replacements"] = {"hacker-elite:login.exit": "old.exit"}
        (root / "scripts").mkdir()
        (root / "scripts/exit.lua").write_text("return {activate=function() return nil end}", encoding="utf-8")
        write_json(root / "manifest.json", manifest)
        result = self.invoke("--pack", root)
        self.assertEqual(result.returncode, 1)
        self.assertIn("login.exit", result.stderr)


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    NATIVE = "--native" in sys.argv[4:]
    unittest.main(argv=[sys.argv[0]])
