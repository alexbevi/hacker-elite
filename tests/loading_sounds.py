# SPDX-License-Identifier: GPL-3.0-or-later
"""Initial connection sound transactions, shared execution and frontend handoff."""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from effect_voices import wav
from initial_loading import custom, dialler_images, scene_images
from login_fixture import login_dataset
from login_help_fixture import custom_help


def fixtures(root):
    login_dataset(
        root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
    )
    scene_images(root)
    dialler_images(root)
    (root / "active").mkdir()
    (root / "sounds").mkdir()
    (root / "sounds/custom.wav").write_bytes(
        wav(struct.pack("<h", 16384) * 66150, bits=16)
    )
    (root / "sounds/bad.wav").write_bytes(b"invalid")
    cases = {
        "custom": 'host.cache_sound("sounds/custom.wav");host.play_sound("sounds/custom.wav",0.5)',
        "silent": "",
        "error": 'host.play_sound("sounds/custom.wav",0.5);error("private-loading-sound")',
        "traversal": 'host.play_sound("../custom.wav",0.5)',
        "nan": 'host.play_sound("sounds/custom.wav",0/0)',
        "integer": 'host.play_sound("sounds/custom.wav",1)',
        "large": 'host.play_sound("sounds/custom.wav",1.1)',
        "overflow": 'for i=1,17 do host.cache_sound("sounds/custom.wav") end',
        "result": 'host.play_sound("sounds/custom.wav",0.5);do return 1 end',
        "module": "",
        "missing-feature": 'host.play_sound("sounds/custom.wav",0.5)',
        "missing": 'host.play_sound("sounds/missing.wav",0.5);host.wait(0)',
        "later-error": 'host.play_sound("sounds/custom.wav",0.5);host.wait(0)',
        "pending": "host.wait(0)",
        "budget": 'host.play_sound("sounds/custom.wav",0.5);while true do end',
    }
    for name, start in cases.items():
        advance = "return nil"
        if name == "later-error":
            advance = 'host.play_sound("sounds/custom.wav",0.5);error("private-loading-sound")'
        if name == "missing":
            advance = 'host.play_sound("sounds/missing.wav",0.5);return nil'
        if name == "pending":
            advance = 'for i=1,16 do host.cache_sound("sounds/custom.wav") end;host.wait(0);return nil'
        source = (
            "return {start=function() "
            + start
            + ";return nil end,advance=function() "
            + advance
            + " end}"
        )
        if name == "module":
            source = 'host.cache_sound("sounds/custom.wav");' + source
        custom(root / name, source, sounds=name != "missing-feature")
    custom_help(
        root / "quiet-help",
        "return {start=function() return nil end,advance=function() return nil end}",
    )


if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(
        prefix="hacker élite loading sounds "
    ) as temporary:
        root = Path(temporary)
        fixtures(root)
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(root), data, base],
            env=env,
            cwd=root,
            capture_output=True,
            text=True,
            timeout=90,
            check=False,
        )
        assert result.returncode == 0, result.stderr
        print(result.stdout, end="")
        # A disposable first-time setting selects loading through the real startup path.
        for name in [None, "custom", "silent", "missing", "error", "module"]:
            preferences = root / ("prefs-" + str(name))
            preferences.mkdir()
            (preferences / "preferences.json").write_text(
                '{"format":"hacker-elite.preferences.v1","game_firsttime":true}',
                encoding="utf-8",
            )
            command = [
                app,
                "--smoke-test",
                "--login",
                "macos",
                str(root),
                data,
                base,
                "--profiles",
                str(root / "active"),
                "--preferences",
                str(preferences),
                "--pack",
                str(root / "quiet-help"),
            ]
            if name:
                command += ["--pack", str(root / name)]
            # Loading has no smoke Exit control, so the shell queues its OS close after first draw.
            result = subprocess.run(
                command,
                env=env,
                cwd=root,
                capture_output=True,
                text=True,
                timeout=25,
                check=False,
            )
            assert (result.returncode == 0) == (name not in ["error", "module"]), (
                name,
                result.stderr,
            )
            assert "private-loading-sound" not in result.stdout + result.stderr
        print(
            "Installed app loading sound startup, custom/silent/unavailable and sanitized failure passed"
        )
