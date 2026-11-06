# SPDX-License-Identifier: GPL-3.0-or-later

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

from catalog_fixture import message, write_json
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset
from public_server_menu_fixture import menu_images

FIXTURES = Path(__file__).parent / "fixtures"
PRESENT = 'host.present("org.example.about:title","org.example.about:subtitle","org.example.about:body","org.example.about:ok","org.example.about:tip",2)'


def pack(root, source, feature=True, loading=False):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/page.lua").write_text(source, encoding="utf-8")
    target = (
        "onboarding.initial-loading" if loading else "onboarding.public-server-about"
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
                else ["public-server-about-v1"]
                if feature
                else []
            ),
            "id": "org.example.handoff" if loading else "org.example.about",
            "version": "1.0.0",
            "title": "Original About fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
            "dependencies": {"org.hackerelite.base": "0.50.0"},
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
            "replacements": {"org.hackerelite.base:" + target: "page"},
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


def fixtures(root):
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
    variants = {
        "custom": "local count=0; return {start=function() "
        + PRESENT
        + '; return nil end,activate=function() count=count+1; if count==1 then host.show_message("org.example.about:title","org.example.about:reply") else host.request_menu() end; return nil end}',
        "silent": "return {start=function() return nil end,activate=function() return nil end}",
        "late-present": "local count=0; return {start=function() return nil end,activate=function() count=count+1; if count==1 then "
        + PRESENT
        + "; else host.request_menu() end; return nil end}",
        "module": "host.request_menu(); return {start=function() return nil end,activate=function() return nil end}",
        "missing-feature": "return {start=function() return nil end,activate=function() return nil end}",
        "failed-start": "return {start=function() "
        + PRESENT
        + '; error("discard") end,activate=function() return nil end}',
        "failed-action": "return {start=function() "
        + PRESENT
        + '; return nil end,activate=function() host.request_menu(); error("discard") end}',
    }
    for name, body in {
        "foreign": PRESENT.replace("org.example.about:body", "org.other:body")
        + "; return nil",
        "layout": PRESENT.replace("org.example.about:body", "org.example.about:long")
        + "; return nil",
        "glyph": PRESENT.replace("org.example.about:body", "org.example.about:glyph")
        + "; return nil",
        "tooltip-glyph": PRESENT.replace(
            "org.example.about:tip", "org.example.about:glyph"
        )
        + "; return nil",
        "duration": PRESENT.replace(",2)", ",-1)") + "; return nil",
        "duplicate": PRESENT + "; host.request_menu(); return nil",
        "wrong-result": PRESENT + "; return true",
        "loop": PRESENT + "; while true do end",
        "forbidden": PRESENT + "; host.open_file(); return nil",
    }.items():
        variants[name] = (
            "return {start=function() "
            + body
            + " end,activate=function() return nil end}"
        )
    for name, source in variants.items():
        pack(root / name, source, feature=name != "missing-feature")


class AboutWindow(unittest.TestCase):
    def test_about_module_is_lazy_before_handoff(self):
        with tempfile.TemporaryDirectory(prefix="hacker élite About app ") as temporary:
            root = Path(temporary)
            login_dataset(root, (FIXTURES / "pseudo-primary.ttf").read_bytes())
            pack(
                root / "custom",
                "host.request_menu(); return {start=function() return nil end,activate=function() return nil end}",
            )
            result = subprocess.run(
                [
                    APP,
                    "--smoke-test",
                    "--login",
                    "macos",
                    str(root),
                    DATA,
                    BASE,
                    "--pack",
                    str(root / "custom"),
                    "--fallback",
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                cwd=root,
                capture_output=True,
                encoding="utf-8",
                timeout=40,
                check=False,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
            self.assertFalse((root / "active").exists())


if __name__ == "__main__":
    APP, DATA, BASE = (str(Path(value).resolve()) for value in sys.argv[1:4])
    if "--contract" in sys.argv[4:]:
        contract = str(Path(sys.argv[sys.argv.index("--contract") + 1]).resolve())
        with tempfile.TemporaryDirectory(prefix="hacker élite About ") as temporary:
            root = Path(temporary)
            fixtures(root)
            subprocess.run(
                [
                    contract,
                    str(root),
                    DATA,
                    BASE,
                    str(FIXTURES / "pseudo-fallback.ttf"),
                ],
                cwd=root,
                timeout=90,
                check=True,
            )
    else:
        unittest.main(argv=[sys.argv[0]])
