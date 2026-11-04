# SPDX-License-Identifier: GPL-3.0-or-later
"""Real SDL dummy-device mixing and teardown with original WAV/UN05 fixtures."""

import json
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from effect_voices import wav
from un05 import un05


def run(probe, contract):
    with tempfile.TemporaryDirectory(prefix="hacker élite output ") as temp:
        root = Path(temp)
        tone = root / "tone.wav"
        tone.write_bytes(wav(struct.pack("<h", 16384) * 33075, rate=11025, bits=16))
        short = root / "short.wav"
        short.write_bytes(wav(struct.pack("<h", 16384), bits=16))
        stereo = root / "stereo.wav"
        stereo.write_bytes(
            wav(
                struct.pack("<hh", 8192, -8192) * 132300,
                channels=2,
                rate=44100,
                bits=16,
            )
        )
        music = root / "tone.uni"
        music.write_bytes(un05())
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(tone), str(short), str(stereo), str(music)],
            cwd=root,
            env=env,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        print(result.stdout, end="")
        result = subprocess.run(
            [probe, str(short), str(music), "--silent"],
            cwd=root,
            env=env,
            capture_output=True,
            text=True,
            timeout=20,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        assert json.loads(result.stdout) == {
            "driver": "dummy",
            "effect_finished": True,
            "music_finished": True,
        }
        result = subprocess.run(
            [probe, str(short), str(music), "--silent"],
            cwd=root,
            env=env | {"SDL_AUDIO_DRIVER": "hacker-elite-no-such-driver"},
            capture_output=True,
            text=True,
            timeout=20,
            check=False,
        )
        assert (
            result.returncode != 0
            and "Audio subsystem initialization failed" in result.stderr
        )
        print(
            "Installed/built playback probe, dummy driver drain and explicit backend failure passed"
        )


if __name__ == "__main__":
    run(*[str(Path(x).resolve()) for x in sys.argv[1:3]])
