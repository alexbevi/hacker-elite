# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise map mode publication with authored resources and selected providers."""

import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from expanded_map import fixtures as map_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    map_fixtures(root, base)
    original = (base / "scripts/desktop_navigation.lua").read_text()
    prefix = original[: original.index("return {")]
    requests = {
        "silent": "return nil",
        "after": 'host.set_map("expanded"); host.play_sound("sounds/close.wav",0.25); error("discard map")',
        "duplicate": 'host.set_map("expanded"); host.set_map("compact"); return nil',
        "wrong": 'host.set_map("expanded"); host.play_sound("sounds/close.wav",0.25); return true',
        "sound-scope": 'host.play_sound("sounds/close.wav",0.25); return nil',
        "gain": 'host.set_map("expanded"); host.play_sound("sounds/close.wav",2.0); return nil',
        "budget": 'host.set_map("expanded"); while true do end',
        "custom": 'host.set_map(action=="expand" and "expanded" or "compact"); host.play_sound("sounds/custom.wav",0.5); return nil',
        "remote": 'if source=="map" then host.set_map(action=="expand" and "expanded" or "compact") else present("login") end; return nil',
        "remote-error": 'if source=="map" then host.set_map("expanded") else present("login"); error("discard page") end; return nil',
    }
    exports = {
        "start": {"function": "start", "arguments": ["string"], "result": "nil"},
        "request": {
            "function": "request",
            "arguments": ["string", "string"],
            "result": "nil",
        },
    }

    def pack(name, target, feature, declared, source):
        directory = root / ("map-handoff-" + name)
        manifest = gameplay_pack(directory)
        manifest["id"] = "org.example.handoff"
        manifest["dependencies"] = {"org.hackerelite.base": "0.48.0"}
        manifest["requires"] += [feature]
        if feature == "desktop-map-v1":
            manifest["requires"].append("desktop-navigation-v1")
        manifest["behaviors"] = {
            "flow": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": declared,
            }
        }
        manifest["replacements"] = {target: "flow"}
        write_json(directory / "manifest.json", manifest)
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        write_json(
            directory / "locales/en.json",
            {
                "format_version": 1,
                "locale": "en",
                "messages": {"status": message("Retained")},
            },
        )

    for name, request in requests.items():
        pack(
            name,
            "org.hackerelite.base:desktop.navigation",
            "desktop-map-v1",
            exports,
            prefix
            + "return {start=function(kind) present(kind); return nil end,request=function(source,action) "
            + request
            + " end}",
        )
    pack(
        "compact-lifetime",
        "org.hackerelite.base:desktop.compact-map",
        "desktop-compact-map-v1",
        {
            "advance": {
                "function": "advance",
                "arguments": ["integer"],
                "result": "boolean",
            },
            "activate": {
                "function": "activate",
                "arguments": ["string", "boolean"],
                "result": "nil",
            },
        },
        'local n=0; return {advance=function() if n==1 then error("hidden compact advanced") end return false end,activate=function() n=n+1; if n==1 then host.expand() else error("compact VM retained") end return nil end}',
    )
    pack(
        "expanded-lifetime",
        "org.hackerelite.base:desktop.expanded-map",
        "desktop-expanded-map-v1",
        {
            "present": {
                "function": "present",
                "arguments": ["integer", "boolean", "boolean", "boolean", "boolean"],
                "result": "string",
            },
            "advance": {
                "function": "advance",
                "arguments": ["integer"],
                "result": "boolean",
            },
            "activate": {
                "function": "activate",
                "arguments": ["string", "string", "boolean", "integer", "number"],
                "result": "nil",
            },
        },
        'local n=0; return {present=function() return "white" end,advance=function() if n==1 then error("hidden expanded advanced") end return false end,activate=function() n=n+1; if n==1 then host.request("close","") else host.status("org.example.handoff:status",1) end return nil end}',
    )
    pack(
        "expanded-invalid",
        "org.hackerelite.base:desktop.expanded-map",
        "desktop-expanded-map-v1",
        {
            "present": {
                "function": "present",
                "arguments": ["integer", "boolean", "boolean", "boolean", "boolean"],
                "result": "string",
            },
            "advance": {
                "function": "advance",
                "arguments": ["integer"],
                "result": "boolean",
            },
            "activate": {
                "function": "activate",
                "arguments": ["string", "string", "boolean", "integer", "number"],
                "result": "nil",
            },
        },
        'return {present=function() return "blue" end,advance=function() return false end,activate=function() return nil end}',
    )


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite map handoff ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        font = Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"
        result = subprocess.run(
            [contract, str(root), data, base, str(font)],
            cwd=root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            check=False,
            timeout=280,
        )
        assert "handoff-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
