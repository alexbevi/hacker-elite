# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected gateway layout, slot rendering and Desktop handoff."""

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
from gateway_layout_fixture import layout_images
from tiff_probe import tiff


def fixtures(root, base):
    connection_fixtures(root, base)
    (root / "data").mkdir(exist_ok=True)
    (root / "data/gatewaydefs.txt").write_text(
        "Columns\nnumgateways 2\nUnused\n0 0 0 0 0 1 200 200 Unused\nmodem 0 0\npower 0 0\n"
        "Gateway ALPHA       \n0 4 4 0 2 7 201 201 Test\ncpu 5 5 45 5 85 5 125 5\n"
        "mem 10 65 30 65 50 65 70 65\nsec 100 65 140 65\nmodem 10 120\npower 100 120\n",
        encoding="ascii",
    )
    layout_images(root, 1, 201, 201)
    (root / "small-diagram.tif").write_bytes(tiff(20, 20, 3, bytes([10, 20, 30]) * 400))
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/gateway_layout.lua").read_text()
    marker = "        return nil\n    end,\n    activate"
    cases = {
        "start-after": original.replace(marker, '        error("discard layout")\n    end,\n    activate'),
        "start-wrong": original.replace(marker, "        return true\n    end,\n    activate"),
        "start-silent": "return {start=function() return nil end,activate=function(action) return nil end}",
        "start-budget": original.replace(marker, "        while true do end\n    end,\n    activate"),
        "start-scope": "local x=host.value('modem')\n" + original,
        "missing": original.replace('prefix .. "title"', '"org.example.layout:missing"'),
        "bad-index": original.replace('host.place("cpu", index,', 'host.place("cpu", 0,'),
        "bad-argument": original.replace('"empty.memory"), 0, ""', '"empty.memory"), 1, ""'),
        "missing-slot": original.replace('        host.place("power", 1, true, prefix .. "power", 0, "")\n', ""),
        "duplicate": original.replace(marker, '        host.place("power",1,true,prefix.."power",0,""); return nil\n    end,\n    activate'),
        "action-after": original.replace("host.request_close()", 'host.request_close(); error("discard close")'),
        "action-wrong": original.replace('        if action == "close" then host.request_close() end\n        return nil', '        host.request_close(); return true'),
        "action-budget": original.replace("host.request_close()", "host.request_close(); while true do end"),
        "action-duplicate": original.replace("host.request_close()", "host.request_close(); host.request_close()"),
        "silent": original.replace("host.request_close()", "-- Suppress close.\n"),
        "custom": original.replace('"org.hackerelite.base:gateway.layout."', '"org.example.layout:"').replace("local filled = index <= cpus", "local filled = false"),
        "feature": original,
        "requires": original,
    }
    messages = json.loads((base / "locales/en.json").read_text())["messages"]

    def pack(name, target, declaration, source, features):
        directory = root / ("layout-" + name)
        model = gameplay_pack(directory)
        model["id"] = "org.example.layout"
        model["dependencies"] = {"org.hackerelite.base": "0.70.0"}
        model["requires"] += features
        declaration = copy.deepcopy(declaration)
        declaration["script"] = "scripts/flow.lua"
        model["behaviors"] = {"flow": declaration}
        model["replacements"] = {"org.hackerelite.base:" + target: "flow"}
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        own = {"notice": message("Synthetic layout")}
        if name == "custom":
            own.update({k.removeprefix("gateway.layout."): copy.deepcopy(v)
                        for k, v in messages.items() if k.startswith("gateway.layout.")})
            own["title"]["text"] = "RACK"
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": own})
        write_json(directory / "manifest.json", model)

    for name, source in cases.items():
        features = ["messageformat-v1", "desktop-gateway-layout-v1"]
        if name == "feature":
            features.remove("desktop-gateway-layout-v1")
        if name == "requires":
            features.remove("messageformat-v1")
        pack(name, "desktop.gateway-layout", manifest["behaviors"]["desktop.gateway-layout"], source, features)
    navigation = (base / "scripts/desktop_navigation.lua").read_text()
    for name in ["open-after", "close-after", "nav-feature", "remote"]:
        source = navigation
        if name in {"open-after", "close-after"}:
            operation = 'host.set_layout("open")' if name == "open-after" else 'host.set_layout("closed")'
            source = source.replace(operation, operation + '; error("discard handoff")')
        if name == "remote":
            source = source.replace('if source == "toolbar" and (', 'if source == "toolbar" and action == "status" then present("login")\n        elseif source == "toolbar" and (', 1)
        features = ["desktop-navigation-v1", "desktop-local-v1", "desktop-map-v1"]
        if name != "nav-feature":
            features.append("desktop-layout-v1")
        pack(name, "desktop.navigation", manifest["behaviors"]["desktop.navigation"], source, features)
    pack("map-resume", "desktop.compact-map", manifest["behaviors"]["desktop.compact-map"],
         'local n=0; return {advance=function() n=n+1; if n>1 then error("map resumed") end return false end,activate=function(action,connected) if action=="expand" then host.expand() else host.disconnect() end return nil end}', ["desktop-compact-map-v1"])
    key = "gateway.layout.title"
    translated = message("Réseau e\u0301", "Synthetic combining-text overview title")
    directory = root / "layout-translation"
    model, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en", messages={key: translated}, replaces=[key])
    model["dependencies"]["org.hackerelite.base"] = "0.70.0"
    write_json(directory / "manifest.json", model)


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite layout ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, text=True, timeout=280, check=False)
        assert "layout-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
