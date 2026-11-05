# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise the selected gameplay keypad without connecting or retail data."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images
from login_fixture import login_dataset


def fixtures(root, base):
    login_dataset(
        root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
    )
    dialler_images(root)
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][
        "desktop.dialler"
    ]
    display = 'host.display("42",4); host.play_sound("sounds/custom.wav",0.5);'
    advances = {
        "silent": "return nil",
        "after": display + ' error("discard progress")',
        "wrong": display + " return true",
        "budget": display + " while true do end",
        "duplicate": 'host.display("42",4); host.display("43",4); return nil',
        "complete-after": 'host.complete(); error("discard completion")',
        "mixed": 'host.complete(); host.display("42",4); return nil',
        "early-sound": 'host.play_sound("sounds/custom.wav",0.5); return nil',
        "cache": 'host.cache_sound("sounds/custom.wav"); return nil',
        "gain": 'host.display("42",4); host.play_sound("sounds/custom.wav",math.huge); return nil',
        "resource": 'host.display("42",4); host.play_sound("../custom.wav",0.5); return nil',
        "digit": 'host.display("42",4294967300); return nil',
        "unicode": 'host.display("Café",4); return nil',
        "long-prefix": 'host.display(string.rep("1",64),1); return nil',
        "show-again": "host.show(100,100); return nil",
        "commands": 'host.display("42",4); for i=1,17 do host.play_sound("sounds/custom.wav",0.5) end return nil',
        "pending": 'host.display("42",4); for i=1,16 do host.play_sound("sounds/custom.wav",0.5) end return nil',
    }
    sources = {
        name: "return {start=function() host.show(100,100); return nil end,advance=function() "
        + body
        + " end}"
        for name, body in advances.items()
    }
    sources.update(
        {
            "custom": 'local n=0; return {start=function() host.cache_sound("sounds/custom.wav"); host.show(30,40); return nil end,advance=function() n=n+1; if n==1 then '
            + display
            + " else host.complete() end return nil end}",
            "instant": 'return {start=function() host.show(100,100); host.complete(); return nil end,advance=function() error("must not advance") end}',
            "start-error": 'return {start=function() host.show(100,100); error("discard start") end,advance=function() return nil end}',
            "no-show": "return {start=function() return nil end,advance=function() return nil end}",
            "module": "host.complete(); return {start=function() return nil end,advance=function() return nil end}",
            "double-show": "return {start=function() host.show(100,100); host.show(100,100); return nil end,advance=function() return nil end}",
            "origin": "return {start=function() host.show(4294967396,100); return nil end,advance=function() return nil end}",
            "feature": "return {start=function() host.show(100,100); return nil end,advance=function() return nil end}",
            "persistent": "return {start=function() host.show(100,100); return nil end,advance=function() return nil end}",
            "signature": "return {start=function() host.show(100,100); return nil end,advance=function() return nil end}",
        }
    )
    for name, source in sources.items():
        directory = root / ("dialler-" + name)
        manifest = gameplay_pack(directory)
        manifest["id"] = "org.example.dialler"
        manifest["dependencies"] = {"org.hackerelite.base": "0.43.0"}
        if name != "feature":
            manifest["requires"].append("desktop-dialler-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "persistent":
            behavior["state_schema"] = 1
        if name == "signature":
            behavior["exports"]["advance"]["arguments"] = []
        manifest["behaviors"] = {"dialler": behavior}
        manifest["replacements"] = {"org.hackerelite.base:desktop.dialler": "dialler"}
        write_json(directory / "manifest.json", manifest)
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(
        prefix="hacker élite desktop dialler "
    ) as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base],
            cwd=directory,
            capture_output=True,
            encoding="utf-8",
            check=False,
            timeout=150,
        )
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
