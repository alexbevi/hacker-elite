# SPDX-License-Identifier: GPL-3.0-or-later
"""Pack-selected music and real dummy playback with authored resources."""

import json
import os
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from effect_voices import wav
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
    for name in TRACKS:
        (game / "music" / (name + ".uni")).write_bytes(un05())
    (game / "sounds").mkdir()
    (game / "sounds/tone.wav").write_bytes(wav(struct.pack("<h", 16384) * 220500, bits=16))
    for name in ["feature", "target"]:
        directory = root / ("retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if name == "feature":
            pack["requires"].append("menu-music-v1")
        else:
            pack["replacements"] = {"hacker-elite:menu.music": "sample.flow"}
        write_json(directory / "manifest.json", pack)
    return game


if __name__ == "__main__":
    contract, probe, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite menu music ") as temp:
        root = Path(temp)
        game = fixtures(root)
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(root), data, base],
            cwd=root,
            env=env,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        print(result.stdout, end="")
        result = subprocess.run([probe, "windows-linux", str(game), data, base], cwd=root, env=env,
                                capture_output=True, text=True, timeout=20, check=False)
        assert result.returncode == 0, result.stderr
        info = json.loads(result.stdout)
        assert info["selection"] == {"resource": "music/bluevalley.uni", "gain": 85 / 128, "repeat": True}
        assert not info["music_finished"]
        song = game / "music/bluevalley.uni"
        original = song.read_bytes()
        song.write_bytes(b"invalid module")
        result = subprocess.run([probe, "windows-linux", str(game), data, base], cwd=root, env=env,
                                capture_output=True, text=True, timeout=20, check=False)
        assert result.returncode == 1 and result.stderr == "Menu music probe failed\n", result.stderr
        song.write_bytes(original)
        print("Built/installed music probe, pack selection/repeat and bounded decoder failure passed")
