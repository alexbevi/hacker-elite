# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected disconnect transaction and gateway acknowledgement."""

import copy
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from map_handoff import fixtures as desktop_fixtures


def fixtures(root, base):
    desktop_fixtures(root, base)
    original = (base / "scripts/desktop_navigation.lua").read_text()
    prefix = original[: original.index("return {")]
    default = 'host.disconnect("org.hackerelite.base:desktop.gateway.blank","org.hackerelite.base:desktop.gateway.blank","org.hackerelite.base:desktop.gateway.disconnected.body","org.hackerelite.base:desktop.gateway.ok","org.hackerelite.base:desktop.gateway.disconnected.tooltip",2000);'
    variants = {
        "silent": "return nil",
        "redirect": 'host.show_message("org.example.disconnect:title","org.example.disconnect:body"); return nil',
        "custom": 'host.disconnect("org.example.disconnect:title","org.example.disconnect:subtitle","org.example.disconnect:body","org.example.disconnect:ok","org.example.disconnect:tip",200); return nil',
        "after": default + ' error("discard disconnect")',
        "wrong": default + " return true",
        "duplicate": default + default + " return nil",
        "second-effect": default + ' present("login"); return nil',
        "budget": default + " while true do end",
        "duration": default.replace("2000", "2147483648") + " return nil",
        "missing": default.replace(
            "org.hackerelite.base:desktop.gateway.disconnected.body",
            "org.example.disconnect:missing",
        )
        + " return nil",
        "layout": default.replace(
            "org.hackerelite.base:desktop.gateway.disconnected.body",
            "org.example.disconnect:layout",
        )
        + " return nil",
        "feature": default + " return nil",
        "requires": default + " return nil",
        "start-scope": default + " return nil",
        "inactive": default + " return nil",
        "sound": default + ' host.play_sound("sounds/custom.wav",0.25); return nil',
        "old-host": 'host.show_gateway("disconnected","org.hackerelite.base:desktop.gateway.blank","org.hackerelite.base:desktop.gateway.blank","org.hackerelite.base:desktop.gateway.disconnected.body","org.hackerelite.base:desktop.gateway.ok","org.hackerelite.base:desktop.gateway.disconnected.tooltip","",""); return nil',
        "present-failure": default + " return nil",
        "ack-after": default + " return nil",
    }
    for name, body in variants.items():
        pack = root / ("map-handoff-disconnect-" + name)
        manifest = gameplay_pack(pack)
        manifest["id"] = "org.example.disconnect"
        manifest["dependencies"] = {"org.hackerelite.base": "0.53.0"}
        manifest["requires"] += ["desktop-map-v1", "desktop-navigation-v1"]
        if name != "feature":
            manifest["requires"].append("desktop-disconnect-v1")
        if name == "requires":
            manifest["requires"].remove("desktop-navigation-v1")
            manifest["requires"].remove("desktop-map-v1")
        manifest["behaviors"] = {
            "navigation": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": {
                    "start": {
                        "function": "start",
                        "arguments": ["string"],
                        "result": "nil",
                    },
                    "request": {
                        "function": "request",
                        "arguments": ["string", "string"],
                        "result": "nil",
                    },
                },
            }
        }
        manifest["replacements"] = {
            "org.hackerelite.base:desktop.navigation": "navigation"
        }
        if name == "present-failure":
            manifest["requires"].append("desktop-expanded-map-v1")
            declaration = json_map_exports(base)
            declaration["script"] = "scripts/map.lua"
            manifest["behaviors"]["map"] = declaration
            manifest["replacements"]["org.hackerelite.base:desktop.expanded-map"] = (
                "map"
            )
            (pack / "scripts/map.lua").write_text(
                'return {present=function(display,saved,routed,localhost,referenced) if not localhost and saved and not routed then return "invalid" end if localhost or routed or (saved and display>0) then return "white" end return "hidden" end,advance=function() return false end,activate=function() host.request("disconnect",""); return nil end}',
                encoding="utf-8",
            )
        write_json(pack / "manifest.json", manifest)
        write_json(
            pack / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {
                    "title": message("Autre titre"),
                    "subtitle": message("Autre écran"),
                    "body": message("Café"),
                    "ok": message("Done"),
                    "tip": message("Continuez"),
                    "layout": message("A\nB\nC\nD"),
                },
            },
        )
        start = default if name == "start-scope" else 'host.show_links("","");'
        ack = (
            'host.show_links("",""); error("discard acknowledgement")'
            if name == "ack-after"
            else 'host.show_links("",""); return nil'
        )
        source = (
            prefix
            + "return {start=function() "
            + start
            + ' return nil end,request=function(source,action) if source=="gateway" then '
            + ack
            + ' elseif source=="map" and action=="expand" then host.set_map("expanded"); return nil elseif source=="map" and action=="close" then host.set_map("compact"); return nil else '
            + body
            + " end end}"
        )
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")


def json_map_exports(base):
    import json

    return copy.deepcopy(
        json.loads((base / "manifest.json").read_text())["behaviors"][
            "desktop.expanded-map"
        ]
    )


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite disconnect ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                "--disconnect",
            ],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=280,
        )
        assert "handoff-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        print("Disconnect checks passed")
