# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected notification cues, publication and shared audio execution."""
import copy
import json
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop import fixtures as desktop_fixtures
from effect_voices import wav
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    desktop_fixtures(root, base)
    for key in ["newmail", "custom"]:
        (root / f"sounds/{key}.wav").write_bytes(wav(struct.pack("<h", 16384) * 66150, bits=16))
    model = json.loads((base / "manifest.json").read_text())
    cue = 'host.play_sound("sounds/newmail.wav",0.25)'
    cases = {
        "custom": 'host.play_sound("sounds/custom.wav",0.5)',
        "silent": "",
        "order": 'n=n+1; assert(index==0 and id==1 and kind==(n==1 and "message" or "mission"));' + cue,
        "error": cue + '; error("arrival-private-error")',
        "wrong": cue + '; do return true end',
        "budget": cue + '; while true do end',
        "duplicate": cue + ';' + cue,
        "path": 'host.play_sound("../newmail.wav",0.25)',
        "nan": 'host.play_sound("sounds/newmail.wav",0/0)',
        "large": 'host.play_sound("sounds/newmail.wav",1.01)',
        "integer": 'host.play_sound("sounds/newmail.wav",1)',
        "scope": cue + '; host.open()',
        "duration-scope": cue,
        "module": cue,
        "feature": cue,
        "late-error": cue + '; if id==2 then error("arrival-private-error") end',
    }
    for name, body in cases.items():
        target = root / ("arrival-" + name)
        manifest = gameplay_pack(target)
        manifest["id"] = "org.example.arrival"
        manifest["requires"] += ["desktop-notifications-v1"]
        if name != "feature":
            manifest["requires"].append("desktop-notifications-sounds-v1")
        manifest["dependencies"] = {"org.hackerelite.base": "0.62.0"}
        declaration = copy.deepcopy(model["behaviors"]["desktop.notifications"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"flow": declaration}
        manifest["replacements"] = {"org.hackerelite.base:desktop.notifications": "flow"}
        prefix = cue + ';' if name == "module" else ''
        duration = cue + ';' if name == "duration-scope" else ''
        source = prefix + 'local n=0; return {duration=function() ' + duration + 'return 1000 end,'
        source += 'activate=function() return nil end,arrive=function(kind,index,id) ' + body + ';return nil end}'
        (target / "scripts/flow.lua").write_text(source, encoding="utf-8")
        write_json(target / "manifest.json", manifest)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite notification sounds ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, env=os.environ | {"SDL_AUDIO_DRIVER": "dummy"}, capture_output=True,
                                text=True, timeout=280, check=False)
        assert not any(value in result.stdout + result.stderr for value in ["notification-private-key", "arrival-private-key", "arrival-private-error"])
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
