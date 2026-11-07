# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise attachment metadata selection with authored desktop data."""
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
    row = 'host.file_row(file.index, prefix .. "files.title", prefix .. "files.tooltip", (position - 1) * (500 // count))'
    selected = 'host.attach_file(slot, prefix .. "file.attached", prefix .. "file.none")\n        host.close_files()'
    assert source.count(row) == 1 and source.count(selected) == 1
    cases = {
        "menu-after": source.replace(row, row + '; error("discard file rows")'),
        "menu-wrong": source.replace(row, row + '; do return true end'),
        "menu-budget": source.replace(row, row + '; while true do end'),
        "duplicate": source.replace(row, row + '; ' + row),
        "bad-index": source.replace(row, row.replace('(file.index,', '(999,')),
        "mixed": source.replace(row, row + '; host.close_addresses()'),
        "choose-after": source.replace(selected, selected + '; error("discard attachment")'),
        "choose-wrong": source.replace(selected, selected + '; do return true end'),
        "choose-budget": source.replace(selected, selected + '; while true do end'),
        "choose-phase": source.replace(selected, selected + "; host.file_count()"),
        "choose-suppress": source.replace(selected, '-- Suppress attachment replacement.'),
        "bad-slot": source.replace('host.attach_file(slot,', 'host.attach_file(6,'),
        "custom": source.replace('host.attach_file(slot,', 'host.attach_file(40,').replace('prefix .. "files.title"', '"org.example.files:title"'),
        "reverse": source.replace('return a.slot < b.slot', 'return a.slot > b.slot'),
    }
    for name, script in cases.items():
        directory = root / ("files-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.files"
        model["dependencies"] = {"org.hackerelite.base": "0.76.0"}
        model["requires"] += ["messageformat-v1", "desktop-compose-v1"]
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.compose"])
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.compose": "flow"}
        (directory / "scripts/flow.lua").write_text(script, encoding="utf-8")
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {"title": {"format": "icu-mf1", "text": "Alias {value}", "arguments": {"value": "string"}, "context": "Custom file presentation."}}})
        write_json(directory / "manifest.json", model)
    directory = root / "files-translation"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages={"desktop.compose.files.title": {"format": "icu-mf1", "text": "Choix e\u0301 {value}", "arguments": {"value": "string"}, "context": "Translated file presentation."},
                                             "desktop.compose.files.empty": message("Aucun fichier e\u0301")},
                                   replaces=["desktop.compose.files.title", "desktop.compose.files.empty"])
    model["requires"].append("messageformat-v1")
    model["dependencies"]["org.hackerelite.base"] = "0.76.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite files ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "files-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
