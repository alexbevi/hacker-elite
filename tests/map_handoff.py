# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise map mode publication with authored resources and selected providers."""

import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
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
        manifest["dependencies"] = {"org.hackerelite.base": "0.80.0"}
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
    target = root / "map-handoff-expanded-invalid"
    target.mkdir()
    manifest, _, _ = catalog_fixture(target)
    key = "map.expanded.save.label"
    manifest.update({
        "id": "org.example.handoff-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {}, "dependencies": {"org.hackerelite.base": "0.80.0"},
        "translations": [{"namespace": "org.hackerelite.base", "locale": "en", "path": "locales/en.json", "replaces": [key]}],
    })
    write_json(target / "manifest.json", manifest)
    write_json(target / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {key: message("\U0010ffff")}})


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
