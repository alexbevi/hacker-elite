# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the selected software launcher with authored resources and packs."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images


def fixtures(root, base):
    connection_fixtures(root, base)
    write_gateway_catalog(root)
    layout_images(root)
    (root / "graphics/theme.txt").write_text(
        "NAME: Software fixture\nAUTHOR: Tests\nCOMMENT: Distinct menu states\n"
        "Background 0.1 0.2 0.3\nDefaultText 0 1 0.5\nTitleText 1 0.25 0\n"
        "ButtonNormalA 0.1 0.2 0.3\nButtonNormalB 0.2 0.3 0.4\n"
        "ButtonHighlightedA 0.6 0.2 0.1\nButtonHighlightedB 0.8 0.3 0.2\n"
        "ButtonClickedA 0.2 0.8 0.3\nButtonClickedB 0.1 0.7 0.2\n"
    )
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/desktop_software.lua").read_text()
    start_marker = "        sound()\n        return nil"
    action = 'host.unavailable(title, version, programs[title].label, prefix .. "unavailable.title", prefix .. "unavailable.body")'
    cases = {
        "start-after": original.replace(start_marker, '        sound(); error("discard start")'),
        "start-wrong": original.replace(start_marker, "        sound(); return true"),
        "start-budget": original.replace(start_marker, "        sound(); while true do end"),
        "scope": "local invalid = host.count()\n" + original,
        "feature": original,
        "requires": original,
        "long-label": original.replace('prefix .. "program.file_copier"', '"org.example.software:title"'),
        "missing": original.replace('prefix .. "category." .. value[2],', '"org.example.software:missing",'),
        "browse-after": original.replace("entries(chosen)", 'entries(chosen); error("discard browse")'),
        "browse-budget": original.replace("entries(chosen)", "entries(chosen); while true do end"),
        "bad-index": original.replace('host.entry(index,', 'host.entry(999,'),
        "bad-duration": original.replace("(row - 1) * step)", "-1)"),
        "duplicate": original.replace('host.menu("program")', 'host.menu("program"); host.menu("program")'),
        "select-missing": original.replace("host.select_category(category)", ""),
        "select-invalid": original.replace("host.select_category(category)", "host.select_category(999)"),
        "anchor-missing": original.replace("host.anchor(-1, false)", ""),
        "bad-phase": original.replace('host.menu("program")', 'host.notice(prefix.."unavailable.title",prefix.."catalogue.unavailable.body","bad")'),
        "activate-after": original.replace(action, action + '; error("discard selection")'),
        "activate-wrong": original.replace(action + "\n                return nil", action + "\n                return true"),
        "advance-after": original.replace('entries(copies) end', 'entries(copies); error("discard versions") end'),
        "advance-budget": original.replace('entries(copies) end', 'entries(copies); while true do end end'),
        "suppress": original.replace(action, "-- Suppress selection."),
        "custom": original.replace('File_Copier = {category = 1, label = prefix .. "program.file_copier"}', 'File_Copier = {category = 2, label = "org.example.software:title"}'),
    }
    # Supply valid exports while deliberately withholding the required start effect.
    cases["start-silent"] = original[:original.index("return {\n    start")] + "return {start=function() return nil end, browse=function(a,b,c) return nil end, advance=function(a,b,c) return nil end, activate=function(a,b) return nil end, dismiss=function(a) return nil end}"
    for name, source in cases.items():
        directory = root / ("software-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.software"
        model["dependencies"] = {"org.hackerelite.base": "0.73.0"}
        model["requires"] += ["messageformat-v1", "desktop-software-v1"]
        if name == "feature":
            model["requires"].remove("desktop-software-v1")
        if name == "requires":
            model["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.software"])
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.software": "flow"}
        (directory / "scripts/flow.lua").write_text(source)
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {"title": message("X" * 1024 if name == "long-label" else "COPIEUR")}})
        write_json(directory / "manifest.json", model)
    directory = root / "software-translation"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages={"desktop.software.program.file_copier": message("Copieur e\u0301")},
                                   replaces=["desktop.software.program.file_copier"])
    model["dependencies"]["org.hackerelite.base"] = "0.73.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite software ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "software-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
