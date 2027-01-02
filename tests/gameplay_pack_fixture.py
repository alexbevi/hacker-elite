# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import json

from catalog_fixture import message, write_json

SOURCE = "-- Original fixture é\nreturn {run=function(x) return x+1 end}\n"


def behavior_script(root, behavior):
    manifest = json.loads((root / "manifest.json").read_text(encoding="utf-8"))
    return root / manifest["behaviors"][behavior]["script"]


def behavior_features(base, model):
    prerequisites = json.loads((base / "feature-prerequisites.json").read_text(encoding="utf-8"))

    def supported(feature, available):
        return all(clause in available if isinstance(clause, str) else not available.isdisjoint(clause)
                   for clause in prerequisites.get(feature, ()))

    features = [feature for feature in model["requires"] if feature not in ("views-v1", "desktop-forms-v1")]
    while True:
        available = set(features)
        retained = [feature for feature in features if supported(feature, available)]
        if retained == features:
            return retained
        features = retained


def gameplay_pack(root):
    (root / "scripts").mkdir(parents=True)
    (root / "locales").mkdir()
    (root / "scripts/flow.lua").write_bytes(SOURCE.encode("utf-8"))
    manifest = {
        "format_version": 1,
        "requires": ["catalogs-v1", "behaviors-v1"],
        "id": "org.example.flow",
        "version": "1.0.0",
        "title": "Original fixture",
        "default_locale": "en",
        "catalogs": {"en": "locales/en.json"},
        "dependencies": {},
        "script_api": 1,
        "lua": "5.5",
        "behaviors": {
            "sample.flow": {
                "script": "scripts/flow.lua",
                "exports": {
                    "start": {
                        "function": "run",
                        "arguments": ["integer"],
                        "result": "integer",
                    }
                },
                "state_schema": None,
            }
        },
        "replacements": {},
        "provenance": {
            "author": "Hacker Elite contributors",
            "license": "GPL-3.0-or-later",
            "source": "Original fixture",
        },
    }
    write_json(root / "manifest.json", manifest)
    write_json(
        root / "locales/en.json",
        {
            "format_version": 1,
            "locale": "en",
            "messages": {"sample.text": message("Original text")},
        },
    )
    return manifest


def no_offers(root, model):
    """Keep small worlds from generating offers that require banks they lack."""
    folder = root / "no-offers"
    pack = gameplay_pack(folder)
    pack["dependencies"] = {"hacker-elite": model["version"]}
    pack["id"] = "org.example.customer-offers"
    pack["requires"].append("mission-generation-v15")
    declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
    declaration["script"] = "scripts/flow.lua"
    pack["behaviors"] = {"generation": declaration}
    pack["replacements"] = {"hacker-elite:missions.generate": "generation"}
    (folder / "scripts/flow.lua").write_text(
        'return {file_completed=function()return "declined" end,'
        'money_transferred=function() return "declined" end,'
        'computer_hacked=function() return "declined" end,'
        'initialize=function() return nil end, generate=function() return nil end,'
        'next_deadline=function(date) return date+3600 end}'
    )
    write_json(folder / "manifest.json", pack)
