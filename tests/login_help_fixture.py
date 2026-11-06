# SPDX-License-Identifier: GPL-3.0-or-later

from catalog_fixture import message, write_json


def custom_help(root, source=None, text="A\u0301V"):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    source = (
        source
        if source is not None
        else (
            'return {start=function() host.reveal_caption("org.example.help:help.body", 1); return nil end}'
        )
    )
    (root / "scripts/help.lua").write_bytes(source.encode("utf-8"))
    manifest = {
        "format_version": 1,
        "requires": ["catalogs-v1", "behaviors-v1", "login-help-v1"],
        "id": "org.example.help",
        "version": "1.0.0",
        "title": "Original custom help fixture",
        "default_locale": "en",
        "catalogs": {"en": "locales/en.json"},
        "dependencies": {"org.hackerelite.base": "0.52.0"},
        "script_api": 1,
        "lua": "5.5",
        "behaviors": {
            "custom.help": {
                "script": "scripts/help.lua",
                "exports": {
                    "start": {"function": "start", "arguments": [], "result": "nil"}
                },
                "state_schema": None,
            }
        },
        "replacements": {"org.hackerelite.base:login.help": "custom.help"},
        "provenance": {
            "author": "Hacker Elite contributors",
            "license": "GPL-3.0-or-later",
            "source": "Original test fixture",
        },
    }
    write_json(root / "manifest.json", manifest)
    write_json(
        root / "locales/en.json",
        {"format_version": 1, "locale": "en", "messages": {"help.body": message(text)}},
    )
    return manifest
