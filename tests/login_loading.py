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
from onboarding_profile import record

FIXTURES = Path(__file__).parent / "fixtures"
def retired_feedback(root, feature=None):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.loading"
    manifest["dependencies"] = {"org.hackerelite.base": "0.127.0"}
    if feature:
        manifest["requires"].append(feature)
    manifest["behaviors"] = {"old.feedback": {"script": "scripts/flow.lua", "state_schema": None,
        "exports": {"report": {"function": "report", "arguments": ["string", "integer"], "result": "nil"}}}}
    manifest["replacements"] = {"org.hackerelite.base:login.load-feedback": "old.feedback"}
    (root / "scripts/flow.lua").write_text("return {report=function() return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


def translation(root, body="Premier essai"):
    root.mkdir()
    manifest, _, _ = catalog_fixture(root)
    manifest.update({"id": "org.example.loading-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {}, "dependencies": {"org.hackerelite.base": "0.127.0"},
        "translations": [{"namespace": "org.hackerelite.base", "locale": "fr", "path": "locales/fr.json", "replaces": []}]})
    write_json(root / "manifest.json", manifest)
    write_json(root / "locales/fr.json", {"format_version": 1, "locale": "fr", "messages": {
        "ui.load.title": message("Chargement"), "ui.load.legacy-import.body": message(body),
    }})


def fixtures(root):
    login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
    records = root / "records"
    records.mkdir()
    selected = record()
    corrupt = bytearray(selected)
    corrupt[-1] ^= 1
    for name, data in {
        "selected": selected,
        "connected": record(stage=2),
        "opaque": b"REDSHIRT original bytes",
        "corrupt": corrupt,
        "version": record(version=2),
        "fields": record(index=8),
        "short": b"UPLKONBD",
        "compression": b"\x1f\x8b broken wrapper",
        "mismatch": record(stage=2, password=b"different"),
    }.items():
        (records / (name + ".bin")).write_bytes(data)
    missing = root / "missing-catalogs"
    missing.mkdir()
    catalog_fixture(missing)
    retired_feedback(root / "retired-feedback", "login-load-feedback-v1")
    retired_feedback(root / "retired-restore", "login-restore-v1")
    retired_feedback(root / "retired-target")
    translation(root / "translation")
    translation(root / "missing-glyph", "\U0010ffff")


class LoadingWindow(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="hacker élite loading app ")
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        login_dataset(self.root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
        self.active = self.root / "active"
        self.active.mkdir()
        (self.active / "Agent.usr").write_bytes(record())
        quiet_help(self.root / "quiet")

    def invoke(self, extra=()):
        return subprocess.run(
            [
                APP,
                "--smoke-test",
                "--login",
                "macos",
                str(self.root),
                DATA,
                BASE,
                "--pack",
                str(self.root / "quiet"),
                "--fallback",
                str(FIXTURES / "pseudo-fallback.ttf"),
                "--startup",
                "login",
                "--profiles",
                str(self.active),
                *extra,
            ],
            cwd=self.root,
            capture_output=True,
            encoding="utf-8",
            timeout=40,
            check=False,
        )

    def test_smoke_leaves_profile_bytes_and_directory_contents_unchanged(self):
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        self.assertEqual((self.active / "Agent.usr").read_bytes(), record())
        self.assertEqual([p.name for p in self.active.iterdir()], ["Agent.usr"])

    def test_retired_features_and_target_reject(self):
        for name, feature, expected in [("feedback", "login-load-feedback-v1", "login-load-feedback-v1"),
                                        ("restore", "login-restore-v1", "login-restore-v1"),
                                        ("target", None, "login.load-feedback")]:
            path = self.root / name
            retired_feedback(path, feature)
            result = self.invoke(["--pack", str(path)])
            self.assertEqual(result.returncode, 1)
            self.assertIn(expected, result.stderr)
            self.assertEqual((self.active / "Agent.usr").read_bytes(), record())


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(
            prefix="hacker élite loading contract "
        ) as tmp:
            root = Path(tmp)
            fixtures(root)
            env = os.environ.copy()
            if "--native" in sys.argv:
                env.pop("SDL_VIDEO_DRIVER", None)
                env.pop("SDL_RENDER_DRIVER", None)
            subprocess.run(
                [
                    contract,
                    str(root),
                    DATA,
                    BASE,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                cwd=root,
                env=env,
                timeout=75,
                check=True,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
