# SPDX-License-Identifier: GPL-3.0-or-later

import os
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset, returning_agent_command
from public_server_menu_fixture import menu_images
from view_fixture import reload_fixture

FIXTURES = Path(__file__).parent / "fixtures"


def fixtures(root, base=None):
    login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
    scene_images(root)
    dialler_images(root)
    menu_images(root)
    (root / "active").mkdir()
    (root / "retired").mkdir()
    (root / "active/Agent.usr").write_bytes(b"opaque\x00\xff")
    translation(root / "translation")
    translation(root / "layout", body="X" * 5000)
    translation(root / "glyph", body="\U0001f600")
    translation(root / "tooltip-glyph", tooltip="\U0001f600")
    for name, feature in [("about-retired-feature", True), ("about-retired-target", False)]:
        retired_about(root / name, feature)
    if base is not None:
        reload_fixture(root, "about")
        shutil.copytree(base, root / "missing-base")
    for path in (root / "missing-base/locales").glob("*.json"):
        catalog = json.loads(path.read_text())
        catalog["messages"].pop("public-server.about.body", None)
        write_json(path, catalog)


def translation(root, locale="fr", body="A\u0301V", tooltip="Next page"):
    root.mkdir()
    manifest, _, _ = catalog_fixture(root)
    entries = {"public-server.title": message("Page FR"), "public-server.about.subtitle": message("Details"),
               "public-server.about.body": message(body), "public-server.about.ok": message("OK"),
               "public-server.about.ok-tooltip": message(tooltip)}
    manifest.update({"id": "org.example.about-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {}, "dependencies": {"hacker-elite": "0.1.0"},
        "translations": [{"namespace": "hacker-elite", "locale": locale, "path": f"locales/{locale}.json", "replaces": list(entries) if locale=="en" else []}]})
    write_json(root / "manifest.json", manifest)
    write_json(root / f"locales/{locale}.json", {"format_version": 1, "locale": locale, "messages": entries})


def retired_about(root, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.about"
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    if feature:
        manifest["requires"].append("public-server-about-v1")
    manifest["behaviors"] = {"old.page": {"script": "scripts/flow.lua", "state_schema": None,
        "exports": {name: {"function": name, "arguments": [], "result": "nil"} for name in ["start", "activate"]}}}
    manifest["replacements"] = {"hacker-elite:onboarding.public-server-about": "old.page"}
    (root / "scripts/flow.lua").write_text("return {start=function() return nil end,activate=function() return nil end}", encoding="utf-8")
    write_json(root / "manifest.json", manifest)


class AboutWindow(unittest.TestCase):
    def test_retired_feature_and_target_reject(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite About app ") as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            for name, feature, expected in [("feature", True, "public-server-about-v1"), ("target", False, "onboarding.public-server-about")]:
                path = root / name
                retired_about(path, feature)
                result = subprocess.run(returning_agent_command([APP, "--smoke-test", "--login", "macos", str(root), DATA, BASE,
                    "--pack", str(path), "--fallback", str(FIXTURES / "pseudo-fallback.ttf")]),
                    cwd=root, capture_output=True, encoding="utf-8", timeout=40, check=False)
                self.assertEqual(result.returncode, 1)
                self.assertIn(expected, result.stderr)
            self.assertFalse((root / "active").exists())


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(prefix="hacker élite About ") as temporary:
            root = Path(temporary)
            fixtures(root, BASE)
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
                timeout=90,
                check=True,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
