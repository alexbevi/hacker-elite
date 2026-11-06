# SPDX-License-Identifier: GPL-3.0-or-later

import os
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from login_fixture import login_dataset


def custom(root, source, feature=True, behavior="proceed"):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/action.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "manifest.json",
        {
            "format_version": 1,
            "requires": ["catalogs-v1", "behaviors-v1"]
            + (["login-navigation-v1"] if feature else []),
            "id": "org.example.navigation",
            "version": "1.0.0",
            "title": "Original navigation fixture",
            "default_locale": "en",
            "catalogs": {"en": "locales/en.json"},
            "dependencies": {"org.hackerelite.base": "0.56.0"},
            "script_api": 1,
            "lua": "5.5",
            "behaviors": {
                "action": {
                    "script": "scripts/action.lua",
                    "exports": {
                        "activate": {
                            "function": "activate",
                            "arguments": ["string"] if behavior == "proceed" else [],
                            "result": "nil",
                        }
                    },
                    "state_schema": None,
                }
            },
            "replacements": {"org.hackerelite.base:login." + behavior: "action"},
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


if __name__ == "__main__":
    binary, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite navigation ") as temporary:
        root = Path(temporary)
        login_dataset(
            root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
        )
        variants = {
            "silent": "return {activate=function(name) return nil end}",
            "custom": 'return {activate=function(name) if name=="" then host.show_message("org.example.navigation:title","org.example.navigation:body") else host.request_load(name .. "-custom") end; return nil end}',
            "after-load": 'return {activate=function(name) host.request_load(name); error("after load") end}',
            "after-message": 'return {activate=function(name) host.show_message("org.example.navigation:title","org.example.navigation:body"); error("after message") end}',
            "wrong-result": "return {activate=function(name) host.request_load(name); return true end}",
            "duplicate": "return {activate=function(name) host.request_load(name); host.request_load(name); return nil end}",
            "module": "host.request_load('name'); return {activate=function(name) return nil end}",
            "foreign": 'return {activate=function(name) host.show_message("org.example.foreign:title","org.example.foreign:body"); return nil end}',
            "nul": 'return {activate=function(name) host.request_load("a\\0b"); return nil end}',
            "utf8": 'return {activate=function(name) host.request_load("\\255"); return nil end}',
            "loop": "return {activate=function(name) host.request_load(name); while true do end end}",
            "missing-feature": "return {activate=function(name) return nil end}",
        }
        for name, source in variants.items():
            custom(root / name, source, name != "missing-feature")
        custom(
            root / "late-module",
            "host.request_options(); return {activate=function() return nil end}",
            behavior="options",
        )
        custom(
            root / "new-error",
            'return {activate=function() host.request_new_user(); error("new request failed") end}',
            behavior="new-user",
        )
        custom(
            root / "wrong-host",
            'return {activate=function() host.request_load("name"); return nil end}',
            behavior="options",
        )
        env = os.environ.copy()
        if "--native" in sys.argv[4:]:
            env.pop("SDL_VIDEO_DRIVER", None)
            env.pop("SDL_RENDER_DRIVER", None)
        subprocess.run(
            [
                binary,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=root,
            env=env,
            check=True,
            timeout=90,
        )
