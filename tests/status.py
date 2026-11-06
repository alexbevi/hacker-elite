# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected status labels, reveals and Desktop lifetime with authored data."""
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
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/desktop_status.lua").read_text()
    marker = "        return nil\n    end,\n    activate"
    cases = {
        "start-after": original.replace(marker, '        error("discard status")\n    end,\n    activate'),
        "start-wrong": original.replace(marker, "        return true\n    end,\n    activate"),
        "start-silent": "return {start=function() return nil end,activate=function(action) return nil end}",
        "start-budget": original.replace(marker, "        while true do end\n    end,\n    activate"),
        "scope": "local value=host.value('uplink-rating')\n" + original,
        "missing": original.replace('prefix .. "none"', '"org.example.status:missing"'),
        "bad-field": original.replace('"uplink-rating"', '"unsupported"'),
        "bad-slot": original.replace('host.caption("legal"', 'host.caption("unsupported"'),
        "bad-rate": original.replace(', "", 50)', ', "", 0)'),
        "overflow": original.replace(', "", 50)', ', "", 2147483647)'),
        "duplicate": original.replace(marker, '        host.caption("legal",prefix.."none",0,"",50); return nil\n    end,\n    activate'),
        "unused": original.replace('"neuromancer", prefix .. "neuromancer", 0,', '"neuromancer", prefix .. "neuromancer", 1,'),
        "action-after": original.replace('host.request_close()', 'host.request_close(); error("discard close")'),
        "action-wrong": original.replace('host.request_close()', 'host.request_close(); return true'),
        "action-budget": original.replace('host.request_close()', 'host.request_close(); while true do end'),
        "silent": original.replace('host.request_close()', '-- Suppress close.\n'),
        "custom": original.replace('prefix .. "title"', '"org.example.status:title"').replace('17 - u,', '99,'),
        "feature": original,
        "requires": original,
    }
    for name, source in cases.items():
        directory = root / ("status-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.status"
        model["dependencies"] = {"org.hackerelite.base": "0.51.0"}
        model["requires"] += ["messageformat-v1", "desktop-status-v1"]
        if name == "feature":
            model["requires"].remove("desktop-status-v1")
        if name == "requires":
            model["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.status"])
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:desktop.status": "flow"}
        (directory / "scripts/flow.lua").write_text(source)
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {"title": message("AGENT")}})
        write_json(directory / "manifest.json", model)
    directory = root / "status-translation"
    key = "desktop.status.rating.uplink.registered"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages={key: message("Élite e\u0301", "Synthetic combining rating label")}, replaces=[key])
    model["dependencies"]["org.hackerelite.base"] = "0.51.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite status ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "status-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
