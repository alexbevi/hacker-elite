# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected hardware inspection and local-pane replacement with authored data."""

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
    original = (base / "scripts/desktop_hardware.lua").read_text()
    marker = "        return nil\n    end,\n    activate"
    cases = {
        "start-after": original.replace(marker, '        error("discard hardware")\n    end,\n    activate'),
        "start-wrong": original.replace(marker, "        return true\n    end,\n    activate"),
        "start-silent": "return {start=function() return nil end,activate=function(action) return nil end}",
        "start-budget": original.replace(marker, "        while true do end\n    end,\n    activate"),
        "start-scope": "local x=host.value('modem')\n" + original,
        "start-request": original.replace(marker, '        host.request("close"); return nil\n    end,\n    activate'),
        "missing": original.replace('prefix .. "title"', '"org.example.hardware:missing"'),
        "bad-value": original.replace('host.value("modem")', 'host.value("unknown")'),
        "bad-index": original.replace("host.cpu(index)", "host.cpu(0)"),
        "bad-slot": original.replace('host.stat("cpu"', 'host.stat("devices"'),
        "bad-rate": original.replace("speed, 50, 0", "speed, -1, 0"),
        "overflow": original.replace("speed, 50, 0", "speed, 2147483647, 0"),
        "duplicate": original.replace(marker, '        host.stat("cpu", prefix.."cpu", 0, 50, 0); return nil\n    end,\n    activate'),
        "action-after": original.replace("host.request(action)", 'host.request(action); error("discard request")'),
        "action-wrong": original.replace("host.request(action)\n        return nil", "host.request(action)\n        return true"),
        "action-budget": original.replace("host.request(action)", "host.request(action); while true do end"),
        "action-duplicate": original.replace("host.request(action)", "host.request(action); host.request(action)"),
        "action-read": original.replace("host.request(action)", 'host.value("modem")'),
        "silent": original.replace("host.request(action)", "-- Suppress this action."),
        "custom": original.replace('"org.hackerelite.base:desktop.hardware."', '"org.example.hardware:"').replace("speed, 50, 0", "speed * 2, 50, 0"),
        "feature": original,
        "requires": original,
    }
    base_messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, source in cases.items():
        directory = root / ("hardware-" + name)
        pack = gameplay_pack(directory)
        pack["id"] = "org.example.hardware"
        pack["dependencies"] = {"org.hackerelite.base": "0.54.0"}
        pack["requires"].append("messageformat-v1")
        if name != "feature":
            pack["requires"].append("desktop-hardware-v1")
        if name == "requires":
            pack["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.hardware"])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"flow": declaration}
        pack["replacements"] = {"org.hackerelite.base:desktop.hardware": "flow"}
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        messages = {"notice": message("Synthetic hardware pack")}
        if name == "custom":
            messages.update({k.removeprefix("desktop.hardware."): copy.deepcopy(v)
                             for k, v in base_messages.items() if k.startswith("desktop.hardware.")})
            messages["title"]["text"] = "RIG"
        write_json(directory / "manifest.json", pack)
        write_json(directory / "locales/en.json", {"format_version": 1, "locale": "en", "messages": messages})
    key = "desktop.hardware.cpu"
    translated = copy.deepcopy(base_messages[key])
    translated["text"] = "CPU e\u0301 {speed,number,::precision-integer group-off}"
    directory = root / "hardware-translation"
    pack, _ = translation_fixture(directory, namespace="org.hackerelite.base", locale="en",
                                   messages={key: translated}, replaces=[key])
    pack["requires"].append("messageformat-v1")
    pack["dependencies"]["org.hackerelite.base"] = "0.54.0"
    write_json(directory / "manifest.json", pack)


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite hardware ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "hardware-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
