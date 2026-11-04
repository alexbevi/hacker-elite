# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected main music commands, custom replacements and real dummy playback."""

import json
import os
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from un05 import un05

TRACKS = ["bluevalley", "serenity", "mystique", "a94final", "symphonic", "myst2"]


def fixtures(root):
    game = root / "game"
    (game / "music").mkdir(parents=True)
    for name in [
        "data",
        "graphics",
        "loading",
        "sounds",
        "music",
        "fonts",
        "patch",
        "patch2",
        "patch3",
    ]:
        with zipfile.ZipFile(game / (name + ".dat"), "w") as archive:
            archive.writestr("fixture", b"authored empty dataset")
    for name in [*TRACKS, "custom"]:
        (game / "music" / (name + ".uni")).write_bytes(un05())
    wrapper = "return {request=function() return nil end,enabled=function(value) return nil end,update=function(ready,finished) %s; return nil end}"
    sources = {
        "custom": 'local played=false; return {request=function() return nil end,enabled=function() return nil end,update=function() if not played then played=true;host.music_start("music/custom.uni",0.0,false) end; return nil end}',
        "silent": wrapper % "",
        "error": wrapper
        % 'host.music_start("music/custom.uni",0.5,true);error("private-music-rule")',
        "double": wrapper
        % 'host.music_start("music/custom.uni",0.5,true);host.music_stop()',
        "traversal": wrapper % 'host.music_start("../custom.uni",0.5,true)',
        "absolute": wrapper % 'host.music_start("/music/custom.uni",0.5,true)',
        "nan": wrapper % 'host.music_start("music/custom.uni",0/0,true)',
        "large-gain": wrapper % 'host.music_start("music/custom.uni",1.1,true)',
        "wrong": wrapper % 'host.music_start("music/custom.uni",0.5,"forever")',
        "budget": wrapper % "while true do end",
        "host": wrapper % 'host.read_file("private-music-rule")',
        "result": wrapper
        % 'host.music_start("music/custom.uni",0.5,true);do return 1 end',
        "module": "host.music_stop();" + wrapper % "",
        "signature": wrapper % "",
        "feature": wrapper % "",
        "state": wrapper % "",
        "missing": wrapper % 'host.music_start("music/missing.uni",0.5,true)',
    }
    for name, source in sources.items():
        pack = root / name
        m = gameplay_pack(pack)
        m["id"] = "org.example.music"
        m["dependencies"] = {"org.hackerelite.base": "0.37.0"}
        m["requires"].append("menu-music-v1")
        m["behaviors"] = {
            "music": {
                "script": "scripts/flow.lua",
                "exports": {
                    key: {"function": key, "arguments": args, "result": "nil"}
                    for key, args in [
                        ("request", []),
                        ("enabled", ["boolean"]),
                        ("update", ["boolean", "boolean"]),
                    ]
                },
                "state_schema": None,
            }
        }
        m["replacements"] = {"org.hackerelite.base:menu.music": "music"}
        if name == "signature":
            m["behaviors"]["music"]["exports"]["update"]["arguments"] = []
        if name == "feature":
            m["requires"].remove("menu-music-v1")
        if name == "state":
            m["behaviors"]["music"]["state_schema"] = 1
        write_json(pack / "manifest.json", m)
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")
    return game


if __name__ == "__main__":
    contract, probe, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite menu music ") as temp:
        root = Path(temp)
        game = fixtures(root)
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, data, base, str(root)],
            cwd=root,
            env=env,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        assert "private-music-rule" not in result.stdout + result.stderr
        print(result.stdout, end="")
        for name in ["base", "custom", "silent"]:
            result = subprocess.run(
                [
                    probe,
                    "windows-linux",
                    str(game),
                    data,
                    base,
                    *([str(root / name)] if name != "base" else []),
                ],
                cwd=root,
                env=env,
                capture_output=True,
                text=True,
                timeout=20,
                check=False,
            )
            assert result.returncode == 0, result.stderr
            info = json.loads(result.stdout)
            if name == "base":
                assert info["provider"] == "org.hackerelite.base:menu.music"
                assert info["selection"] == {
                    "resource": "music/bluevalley.uni",
                    "gain": 85 / 128,
                    "repeat": True,
                }
                assert not info["music_finished"]
            elif name == "custom":
                assert info["provider"] == "org.example.music:music"
                assert info["selection"] == {
                    "resource": "music/custom.uni",
                    "gain": 0,
                    "repeat": False,
                }
                assert info["music_finished"]
            else:
                assert info["selection"] is None and info["music_finished"]
        for name in ["module", "error", "missing"]:
            result = subprocess.run(
                [probe, "windows-linux", str(game), data, base, str(root / name)],
                cwd=root,
                env=env,
                capture_output=True,
                text=True,
                timeout=20,
                check=False,
            )
            assert result.returncode != 0 and "private-music-rule" not in result.stderr
        print(
            "Installed/built selected music, custom/silent policy and bounded sanitized failure passed"
        )
