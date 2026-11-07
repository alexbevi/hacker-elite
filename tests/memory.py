# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected memory presentation and live local-pane ownership with authored inputs."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images
from links import scroll_images


def fixtures(root, base):
    connection_fixtures(root, base)
    write_gateway_catalog(root)
    layout_images(root)
    scroll_images(root)
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/desktop_memory.lua").read_text()
    cases = {
        "silent-start": "return {start=function() return nil end,refresh=function() return nil end,activate=function(a,r) return nil end}",
        "start-after": original.replace("        refresh()\n", '        refresh(); error("discard rows")\n'),
        "start-wrong": original.replace("        refresh()\n        return nil", "        refresh()\n        return true"),
        "start-budget": original.replace("        refresh()\n", "        while true do end\n"),
        "scope": "local x=host.value('capacity')\n" + original,
        "missing": original.replace('prefix .. "capacity"', '"org.example.memory:missing"'),
        "duplicate": original.replace('host.capacity(prefix .. "capacity", capacity)', 'host.capacity(prefix .. "capacity", capacity); host.capacity(prefix .. "capacity", capacity)'),
        "bad-index": original.replace('host.row(row, group', 'host.row(0, group'),
        "bad-group": original.replace('"program", group,', '"program", 257,'),
        "refresh-after": original.replace('refresh = function() refresh(); return nil end', 'refresh = function() refresh(); error("discard refresh") end'),
        "action-after": original.replace('host.highlight(file_at(host.value("offset") + row - 1))', 'host.highlight(1); error("discard hover")'),
        "close-after": original.replace('host.request_close()', 'host.request_close(); error("discard close")'),
        "close-wrong": original.replace('host.request_close()', 'host.request_close(); return true'),
        "silent": original.replace('host.request_close()', '-- Suppress close.\n'),
        "no-label": original.replace('                host.label(row, prefix .. "file", files[group].title, prefix .. "version", files[group].version)\n', ''),
        "custom": original.replace('group == 0 and "empty" or "program"', '"data"'),
        "feature": original,
        "requires": original,
    }
    for name, source in cases.items():
        directory = root / ("memory-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.memory"
        model["dependencies"] = {"org.hackerelite.base": "0.61.0"}
        model["requires"] += ["messageformat-v1", "desktop-memory-v1"]
        if name == "feature":
            model["requires"].remove("desktop-memory-v1")
        if name == "requires":
            model["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.memory"])
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.memory": "flow"}
        (directory / "scripts/flow.lua").write_text(source)
        write_json(directory / "manifest.json", model)
    directory = root / "memory-translation"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en", messages={
        "desktop.memory.title": {"format": "plain", "text": "Mémoire e\u0301", "context": "Synthetic combining title"},
        "desktop.memory.capacity": {"format": "icu-mf1", "text": "Capacité {memory,number,::precision-integer group-off}", "arguments": {"memory": "integer"}, "context": "Synthetic capacity"},
    }, replaces=["desktop.memory.title", "desktop.memory.capacity"])
    model["requires"].append("messageformat-v1")
    model["dependencies"]["org.hackerelite.base"] = "0.61.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite memory ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "memory-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
