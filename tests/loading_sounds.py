# SPDX-License-Identifier: GPL-3.0-or-later
"""Initial connection sound transactions, shared execution and frontend handoff."""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from effect_voices import wav
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset
from login_text_fixture import quiet_help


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
    quiet_help(root / "quiet-help")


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
        for name in ["default", "unavailable"]:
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
            if name == "unavailable":
                (root / "sounds").rename(root / "sounds-hidden")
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
            assert result.returncode == 0, (
                name,
                result.stderr,
            )
        print(
            "App loading sound startup/close with unavailable optional audio passed"
        )
