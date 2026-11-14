# SPDX-License-Identifier: GPL-3.0-or-later
"""Catalog failures and retired Desktop navigation declarations."""
import copy
import json
from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack

RETIRED_FEATURES = [
    "desktop-navigation-v1", "desktop-map-v1", "desktop-disconnect-v1",
    "desktop-connection-v1", "desktop-public-server-v1", "desktop-quick-link-v1",
    "desktop-account-v1", "desktop-bank-pages-v1", "desktop-layout-v1",
    "desktop-local-v1", "desktop-compose-v1", "desktop-mail-v1", "desktop-software-v1",
]


def translations(root, base, prefix, cases, locale="en"):
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))["messages"]
    for name, entries in cases:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / (prefix + name)
        pack, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale=locale,
                                       messages=messages, replaces=list(entries) if locale == "en" else [])
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["org.hackerelite.base"] = "0.134.0"
        write_json(directory / "manifest.json", pack)


def retired_packs(root, base):
    for feature in [*RETIRED_FEATURES, "target"]:
        directory = root / ("desktop-retired-" + feature)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"org.hackerelite.base": "0.134.0"}
        if feature == "target":
            pack["replacements"] = {"org.hackerelite.base:desktop.navigation": "sample.flow"}
        else:
            pack["requires"].append(feature)
        write_json(directory / "manifest.json", pack)
