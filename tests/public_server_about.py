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
from login_fixture import login_dataset
from public_server_menu_fixture import menu_images

FIXTURES = Path(__file__).parent / "fixtures"


def pack(root, source, loading=False):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/page.lua").write_text(source, encoding="utf-8")
    target = (
        "onboarding.initial-loading" if loading else None
    )
    exports = ("start", "advance") if loading else ("start", "activate")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "behaviors-v1"]
            + (
                ["initial-loading-v1", "initial-loading-handoff-v1"]
                if loading
                else []
            ),
            "id": "org.example.handoff" if loading else "org.example.about",
            "version": "1.0.0",
            "title": "Original About fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
            "dependencies": {"org.hackerelite.base": "0.72.0"},
            "script_api": 1,
            "lua": "5.5",
            "behaviors": {
                "page": {
                    "script": "scripts/page.lua",
                    "exports": {
                        name: {"function": name, "arguments": [], "result": "nil"}
                        for name in exports
                    },
                    "state_schema": None,
                }
            },
            "replacements": {"org.hackerelite.base:" + target: "page"} if loading else {},
            "provenance": {
                "author": "Hacker Elite contributors",
                "source": "Original test",
                "license": "GPL-3.0-or-later",
            },
        },
    )
    for locale, title, body in (
        ("en", "Page", "A\u0301V"),
        ("fr", "Page FR", "A\u0301V"),
    ):
        write_json(
            root / f"locales/{locale}.json",
            {
                "format_version": 1,
                "locale": locale,
                "messages": {
                    "title": message(title),
                    "subtitle": message("Details"),
                    "body": message(body),
                    "ok": message("OK"),
                    "tip": message("Next page"),
                    "reply": message("Reply"),
                    "long": message("X" * 5000),
                    "glyph": message("\U0001f600"),
                },
            },
        )


def fixtures(root, base=None):
    login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
    scene_images(root)
    dialler_images(root)
    menu_images(root)
    (root / "active").mkdir()
    (root / "retired").mkdir()
    (root / "active/Agent.usr").write_bytes(b"opaque\x00\xff")
    pack(
        root / "handoff",
        "return {start=function() host.request_public_server(); return nil end,advance=function() return nil end}",
        loading=True,
    )
    pack(
        root / "handoff-failed",
        'return {start=function() host.wait(0); return nil end,advance=function() host.request_public_server(); error("discard") end}',
        loading=True,
    )
    pack(
        root / "handoff-duplicate",
        "return {start=function() host.wait(0); return nil end,advance=function() host.request_public_server(); host.request_public_server(); return nil end}",
        loading=True,
    )
    translation(root / "translation")
    translation(root / "layout", body="X" * 5000)
    translation(root / "glyph", body="\U0001f600")
    translation(root / "tooltip-glyph", tooltip="\U0001f600")
    for name, feature in [("about-retired-feature", True), ("about-retired-target", False)]:
        retired_about(root / name, feature)
    if base is not None:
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
        "default_locale": None, "catalogs": {}, "dependencies": {"org.hackerelite.base": "0.72.0"},
        "translations": [{"namespace": "org.hackerelite.base", "locale": locale, "path": f"locales/{locale}.json", "replaces": list(entries) if locale=="en" else []}]})
    write_json(root / "manifest.json", manifest)
    write_json(root / f"locales/{locale}.json", {"format_version": 1, "locale": locale, "messages": entries})


def retired_about(root, feature=False):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.about"
    manifest["dependencies"] = {"org.hackerelite.base": "0.72.0"}
    if feature:
        manifest["requires"].append("public-server-about-v1")
    manifest["behaviors"] = {"old.page": {"script": "scripts/flow.lua", "state_schema": None,
        "exports": {name: {"function": name, "arguments": [], "result": "nil"} for name in ["start", "activate"]}}}
    manifest["replacements"] = {"org.hackerelite.base:onboarding.public-server-about": "old.page"}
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
                result = subprocess.run([APP, "--smoke-test", "--login", "macos", str(root), DATA, BASE,
                    "--startup", "login", "--pack", str(path), "--fallback", str(FIXTURES / "pseudo-fallback.ttf")],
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
