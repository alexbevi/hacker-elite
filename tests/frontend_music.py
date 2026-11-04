# SPDX-License-Identifier: GPL-3.0-or-later
"""Frontend ownership and installed live application audio, using authored inputs."""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset
from login_help_fixture import custom_help
from menu_music import fixtures as music_fixtures

if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite frontend music ") as temp:
        root = Path(temp)
        login_dataset(
            root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
        )
        scene_images(root)
        dialler_images(root)
        (root / "active").mkdir()
        (root / "preferences").mkdir()
        (root / "retired").mkdir()
        custom_help(
            root / "quiet-help",
            "return {start=function() return nil end,advance=function() return nil end}",
        )
        music = root / "music-packs"
        music.mkdir()
        game = music_fixtures(music)
        # Reuse selected-music fixtures without replacing the frontend artwork.
        (root / "music").mkdir()
        for path in (game / "music").iterdir():
            (root / "music" / path.name).write_bytes(path.read_bytes())
        for name in ["custom", "silent", "module", "missing"]:
            shutil.copytree(music / name, root / name)
        shutil.copytree(music / "custom", root / "later")
        (root / "later/scripts/flow.lua").write_text(
            'local calls=0; return {request=function() return nil end,enabled=function() return nil end,update=function() calls=calls+1; if calls>1 then error("private-music-rule") end; host.music_start("music/custom.uni",0.5,true);return nil end}',
            encoding="utf-8",
        )
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(root), data, base],
            env=env,
            cwd=root,
            capture_output=True,
            text=True,
            check=False,
            timeout=60,
        )
        assert result.returncode == 0, result.stderr
        print(result.stdout, end="")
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
            str(root / "preferences"),
            "--startup",
            "login",
        ]
        for pack in [None, "custom", "silent", "module", "missing", "later"]:
            result = subprocess.run(
                command + (["--pack", str(root / pack)] if pack else []),
                env=env,
                cwd=root,
                capture_output=True,
                text=True,
                check=False,
                timeout=30,
            )
            assert (result.returncode == 0) == (pack in [None, "custom", "silent"]), (
                pack,
                result.stderr,
            )
            assert "private-music-rule" not in result.stdout + result.stderr
        result = subprocess.run(
            command,
            env=env | {"SDL_AUDIO_DRIVER": "hacker-elite-invalid"},
            cwd=root,
            capture_output=True,
            text=True,
            check=False,
            timeout=20,
        )
        assert result.returncode != 0
        # Asset-free shell and static previews must never initialize audio.
        for args in [
            [app, "--smoke-test"],
            [app, "--smoke-test", "--login-preview", "macos", str(root), data, base],
        ]:
            result = subprocess.run(
                args,
                env=env | {"SDL_AUDIO_DRIVER": "hacker-elite-invalid"},
                cwd=root,
                capture_output=True,
                text=True,
                check=False,
                timeout=20,
            )
            assert result.returncode == 0, result.stderr
        print(
            "Live app selected music/errors and asset-free/static audio independence passed"
        )
