# SPDX-License-Identifier: GPL-3.0-or-later
"""Check address selection and selected policy with authored desktop data."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    manifest = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    source = (base / "scripts/desktop_compose.lua").read_text(encoding="utf-8")
    row = 'host.address_row(index, prefix .. "address.contact", prefix .. "address.tooltip", index * (500 // count))'
    selected = 'host.animate("to", to, #to * 50)\n        host.close_addresses()'
    cases = {
        "menu-after": source.replace(row, row + '; error("discard address rows")'),
        "menu-wrong": source.replace(row, row + '; return true'),
        "menu-budget": source.replace(row, row + '; while true do end'),
        "duplicate": source.replace(row, row + '; ' + row),
        "bad-index": source.replace(row, row.replace('(index,', '(999,')),
        "choose-after": source.replace(selected, selected + '; error("discard recipient")'),
        "choose-wrong": source.replace(selected, selected + '; do return true end'),
        "choose-budget": source.replace(selected, selected + '; while true do end'),
        "choose-suppress": source.replace(selected, '-- Suppress recipient replacement.'),
        "custom": source.replace('local to = host.fit("to", host.contact(index))', 'local to = "custom recipient"').replace('prefix .. "address.contact"', '"org.example.address:contact"'),
        "reverse": source.replace("for index = 0, count - 1 do", "for index = count - 1, 0, -1 do"),
    }
    for name, script in cases.items():
        directory = root / ("address-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.address"
        model["dependencies"] = {"org.hackerelite.base": "0.85.0"}
        model["requires"] += ["messageformat-v1", "desktop-compose-v1"]
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.compose"])
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.compose": "flow"}
        (directory / "scripts/flow.lua").write_text(script, encoding="utf-8")
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {"contact": {"format": "icu-mf1", "text": "Alias {value}", "arguments": {"value": "string"}, "context": "Custom contact presentation."}}})
        write_json(directory / "manifest.json", model)
    directory = root / "address-translation"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages={"desktop.compose.address.contact": {"format": "icu-mf1", "text": "Choix e\u0301 {value}", "arguments": {"value": "string"}, "context": "Translated contact presentation."},
                                             "desktop.compose.address.empty": message("Aucun contact e\u0301")},
                                   replaces=["desktop.compose.address.contact", "desktop.compose.address.empty"])
    model["requires"].append("messageformat-v1")
    model["dependencies"]["org.hackerelite.base"] = "0.85.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite address ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "address-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
