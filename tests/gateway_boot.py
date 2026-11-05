# SPDX-License-Identifier: GPL-3.0-or-later

import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json

BEGIN = (
    'host.begin_download("org.example.boot:title","org.example.boot:tip",'
    '"org.example.boot:percent",200)'
)
CHECK = 'host.check("org.example.boot:check","org.example.boot:ok")'


def program(start="", advance="", locals=""):
    return (
        locals
        + "return {start=function() "
        + start
        + "; return nil end,advance=function() "
        + advance
        + "; return nil end}"
    )


def fixtures(root):
    variants = {
        "custom": program(
            BEGIN + "; host.wait(1)",
            "n=n+1; if n==1 then "
            'host.progress(37,"org.example.boot:percent","org.example.boot:package"); host.wait(1) '
            "elseif n==2 then "
            + CHECK
            + "; host.wait(1) else host.request_completion() end",
            "local n=0; ",
        ),
        "silent": program(),
        "bad-start": program(BEGIN + '; error("discard")'),
        "bad-advance": program(
            BEGIN + "; host.wait(1)", CHECK + '; host.wait(1); error("discard")'
        ),
        "wrong-result": "return {start=function() "
        + BEGIN
        + "; return true end,advance=function() return nil end}",
        "no-result": "return {start=function() "
        + BEGIN
        + " end,advance=function() return nil end}",
        "duplicate": program(CHECK + "; " + CHECK),
        "module": BEGIN + "; " + program(),
        "missing-feature": program(),
        "wrong-export": program(),
        "state-schema": program(),
    }
    invalid = {
        "foreign": BEGIN.replace("org.example.boot:title", "org.unowned:title"),
        "layout": BEGIN.replace("org.example.boot:title", "org.example.boot:long"),
        "glyph": BEGIN.replace("org.example.boot:title", "org.example.boot:glyph"),
        "duration": BEGIN.replace(",200)", ",0)"),
        "duration-overflow": BEGIN.replace(",200)", ",600001)"),
        "type": BEGIN.replace(",200)", ',"200")'),
        "percent-signature": BEGIN.replace(
            "org.example.boot:percent", "org.example.boot:bad-percent"
        ),
        "wait-zero": "host.wait(0)",
        "duplicate-wait": "host.wait(1); host.wait(2)",
        "wait-complete": "host.wait(1); host.request_completion()",
        "complete-wait": "host.request_completion(); host.wait(1)",
        "complete-check": "host.request_completion(); " + CHECK,
        "no-bar": "host.download_width()",
        "loop": "while true do end",
    }
    for name, source in invalid.items():
        variants[name] = program(source)
    for name, source in variants.items():
        target = root / name
        (target / "scripts").mkdir(parents=True)
        (target / "locales").mkdir()
        (target / "scripts/boot.lua").write_text(source, encoding="utf-8")
        write_json(
            target / "manifest.json",
            {
                "format_version": 1,
                "requires": ["catalogs-v1", "messageformat-v1", "behaviors-v1"]
                + ([] if name == "missing-feature" else ["gateway-boot-v1"]),
                "id": "org.example.boot",
                "version": "1.0.0",
                "title": "Original boot fixture",
                "default_locale": "en",
                "catalogs": {"en": "locales/en.json", "fr": "locales/fr.json"},
                "dependencies": {"org.hackerelite.base": "0.42.0"},
                "script_api": 1,
                "lua": "5.5",
                "behaviors": {
                    "boot": {
                        "script": "scripts/boot.lua",
                        "exports": {
                            n: {
                                "function": n,
                                "arguments": ["integer"]
                                if name == "wrong-export" and n == "advance"
                                else [],
                                "result": "nil",
                            }
                            for n in ["start", "advance"]
                        },
                        "state_schema": 1 if name == "state-schema" else None,
                    }
                },
                "replacements": {"org.hackerelite.base:session.boot": "boot"},
                "provenance": {
                    "author": "Hacker Elite contributors",
                    "source": "Original synthetic contract fixture",
                    "license": "GPL-3.0-or-later",
                },
            },
        )
        for locale in ["en", "fr"]:
            write_json(
                target / f"locales/{locale}.json",
                {
                    "format_version": 1,
                    "locale": locale,
                    "messages": {
                        "title": message("Écran" if locale == "fr" else "Custom boot"),
                        "tip": message("Chargement"),
                        "package": message("Paquet"),
                        "check": message("Vérification"),
                        "ok": message("Oui"),
                        "long": message("X" * 5000),
                        "glyph": message("\U0001f680"),
                        "percent": {
                            "format": "icu-mf1",
                            "text": "{percent,number,::precision-integer group-off} %",
                            "arguments": {"percent": "integer"},
                            "context": "Boot percent fixture",
                        },
                        "bad-percent": {
                            "format": "icu-mf1",
                            "text": "{other}",
                            "arguments": {"other": "string"},
                            "context": "Intentionally incompatible formatter argument",
                        },
                    },
                },
            )


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    # Every recovered line is catalog-owned; provenance keeps the native inventory.
    messages = json.loads((Path(base) / "locales/en.json").read_text())["messages"]
    provenance = json.loads((Path(base) / "provenance/gateway-boot.json").read_text())
    for key, native in provenance["strings"].items():
        assert messages[key]["text"] == native
    with tempfile.TemporaryDirectory(prefix="hacker élite boot ") as temp:
        root = Path(temp)
        fixtures(root)
        subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
            ],
            cwd=root,
            timeout=120,
            check=True,
        )
