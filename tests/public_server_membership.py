# SPDX-License-Identifier: GPL-3.0-or-later

import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from login_fixture import login_dataset, returning_agent_command
from public_server_about import fixtures as about_fixtures
from view_fixture import reload_fixture

FIXTURES = Path(__file__).parent / "fixtures"


def translation(root, body="A\u0301V", tooltip="Inscription"):
    root.mkdir()
    manifest, _, _ = catalog_fixture(root)
    entries = {
        "public-server.title": message("Serveur"),
        "public-server.membership.subtitle": message("Inscription"),
        "public-server.membership.body": message(body),
        "public-server.membership.cancel": message("Annuler"),
        "public-server.membership.cancel-tooltip": message("Retour au menu"),
        "public-server.membership.continue": message("Continuer"),
        "public-server.membership.continue-tooltip": message(tooltip),
    }
    manifest.update({
        "id": "org.example.membership-text",
        "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None,
        "catalogs": {},
        "dependencies": {"hacker-elite": "0.1.0"},
        "translations": [{"namespace": "hacker-elite", "locale": "fr",
                          "path": "locales/fr.json", "replaces": []}],
    })
    write_json(root / "manifest.json", manifest)
    write_json(root / "locales/fr.json", {"format_version": 1, "locale": "fr", "messages": entries})


def retired_membership(root, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.membership"
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    if feature:
        manifest["requires"].append("public-server-membership-v1")
    manifest["behaviors"] = {"old.page": {
        "script": "scripts/flow.lua", "state_schema": None,
        "exports": {
            "start": {"function": "start", "arguments": [], "result": "nil"},
            "activate": {"function": "activate", "arguments": ["string"], "result": "nil"},
        },
    }}
    manifest["replacements"] = {"hacker-elite:onboarding.public-server-membership": "old.page"}
    (root / "scripts/flow.lua").write_text("return {start=function() return nil end,activate=function(action) return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


def fixtures(root, base=None):
    about_fixtures(root)
    translation(root / "membership-translation")
    translation(root / "membership-layout", body="X" * 5000)
    translation(root / "membership-glyph", body="\U0010ffff")
    translation(root / "membership-tooltip-glyph", tooltip="\U0010ffff")
    retired_membership(root / "membership-retired-feature", True)
    retired_membership(root / "membership-retired-target")
    if base is not None:
        reload_fixture(root, "membership")
        shutil.copytree(base, root / "missing-membership-base")
        for path in (root / "missing-membership-base/locales").glob("*.json"):
            catalog = json.loads(path.read_text())
            catalog["messages"].pop("public-server.membership.body", None)
            write_json(path, catalog)


class MembershipWindow(unittest.TestCase):
    def test_retired_feature_and_target_reject(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite retired membership ") as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            for name, feature, expected in [("feature", True, "public-server-membership-v1"),
                                            ("target", False, "onboarding.public-server-membership")]:
                path = root / name
                retired_membership(path, feature)
                result = subprocess.run(
                    returning_agent_command([APP, "--smoke-test", "--login", "macos", str(root), DATA, BASE,
                     "--pack", str(path), "--fallback", str(FIXTURES / "pseudo-fallback.ttf")]),
                    cwd=root, capture_output=True, encoding="utf-8", timeout=40, check=False,
                )
                self.assertEqual(result.returncode, 1)
                self.assertIn(expected, result.stderr)
            self.assertFalse((root / "active").exists())


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(prefix="hacker élite membership ") as temporary:
            root = Path(temporary)
            fixtures(root, BASE)
            env = os.environ.copy()
            if "--native" in sys.argv:
                env.pop("SDL_VIDEO_DRIVER", None)
                env.pop("SDL_RENDER_DRIVER", None)
            subprocess.run([contract, str(root), DATA, BASE, str(FIXTURES / "pseudo-fallback.ttf")],
                           cwd=root, env=env, timeout=90, check=True)
    else:
        unittest.main(argv=[sys.argv[0]])
