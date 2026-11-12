# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import catalog_fixture, write_json
from gameplay_pack_fixture import gameplay_pack
from login_fixture import login_dataset
from login_text_fixture import quiet_help

FIXTURES = Path(__file__).parent / "fixtures"


def retired_roster(root, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.roster"
    manifest["dependencies"] = {"org.hackerelite.base": "0.120.0"}
    if feature:
        manifest["requires"].append("login-roster-v1")
    manifest["behaviors"] = {"old.selection": {
        "script": "scripts/flow.lua", "state_schema": None,
        "exports": {"select": {"function": "select", "arguments": ["string"], "result": "nil"}},
    }}
    manifest["replacements"] = {"org.hackerelite.base:login.select-agent": "old.selection"}
    (root / "scripts/flow.lua").write_text("return {select=function() return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


class RosterWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite roster ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.active = self.root / "active"
        self.active.mkdir()
        (self.active / "Agent.usr").write_bytes(b"opaque original profile\x00\xff")
        quiet_help(self.root / "quiet")
        (self.root / "retired").mkdir()
        (self.root / "preferences").mkdir()

    def invoke(self, directory=None, extra=(), mode="--login", locale="en"):
        env = os.environ.copy()
        if NATIVE:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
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
                *(["--retired-profiles", str(self.root / "retired"), "--preferences", str(self.root / "preferences")] if mode == "--login" else []),
                "--locale",
                locale,
                *extra,
            ],
            cwd=self.root,
            env=env,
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

    def test_retired_feature_and_target_reject(self):
        for name, feature, expected in [("feature", True, "login-roster-v1"), ("target", False, "login.select-agent")]:
            path = self.root / name
            retired_roster(path, feature)
            result = self.invoke(extra=("--pack", str(path)))
            self.assertEqual(result.returncode, 1)
            self.assertIn(expected, result.stderr)

    def test_unrenderable_name_is_not_logged(self):
        private = self.active / "roster-secret\ue000.usr"
        (self.active / "Agent.usr").rename(private)
        result = self.invoke()
        self.assertEqual(result.returncode, 1)
        self.assertIn("Roster unavailable", result.stderr)
        self.assertNotIn("roster-secret", result.stderr)
        self.assertEqual(private.read_bytes(), b"opaque original profile\x00\xff")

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
    NATIVE = "--native" in sys.argv[4:]
    if "--contract" in sys.argv[4:]:
        binary = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite roster contract "
        ) as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            missing = root / "missing-catalogs"
            missing.mkdir()
            catalog_fixture(missing)
            retired_roster(root / "retired-feature", True)
            retired_roster(root / "retired-target")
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
