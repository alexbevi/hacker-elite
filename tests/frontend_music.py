# SPDX-License-Identifier: GPL-3.0-or-later

"""Frontend ownership and installed live application audio, using authored inputs."""

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from archive_probe import archive
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset, returning_agent_command
from login_text_fixture import quiet_help
from menu_music import fixtures as music_fixtures
from view_fixture import view_pack

if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite frontend music ") as temp:
        root = Path(temp)
        login_dataset(
            root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
        )
        # Keep songs loose so missing-file checks cannot use an archive fallback.
        (root / "music.dat").write_bytes(archive([]))
        scene_images(root)
        dialler_images(root)
        (root / "active").mkdir()
        (root / "preferences").mkdir()
        (root / "retired").mkdir()
        quiet_help(root / "quiet-help")
        music = root / "music-packs"
        music.mkdir()
        game = music_fixtures(music)
        # Reuse selected-music fixtures without replacing the frontend artwork.
        (root / "music").mkdir()
        for path in (game / "music").iterdir():
            (root / "music" / path.name).write_bytes(path.read_bytes())
        for name in ["retired-feature", "retired-target"]:
            shutil.copytree(music / name, root / name)
        for name, source in {
            "choose-music": """
return {handle = function(state)
  assert(state == "")
  host.start("music/myst2.uni", 0.25, false)
  return "selected"
end}
""",
            "broken-music": """
return {handle = function()
  host.start("music/myst2.uni", 0.25, false)
  error("rejected selection")
end}
""",
        }.items():
            folder = view_pack(root, "0.1.0", name, "menu-music")
            (folder / "layout.lua").write_text(source, encoding="utf-8")
        delayed = view_pack(root, "0.1.0", "delayed-music", "frontend-music-request")
        (delayed / "layout.lua").write_text("""
return {request = function(previous, current)
  return previous == "login" and current == "loading"
end}
""", encoding="utf-8")
        reload = view_pack(root, "0.1.0", "reload-music", "frontend-music-request")
        (reload / "layout.lua").write_text("return {request = function() return false end}", encoding="utf-8")
        tests = Path(__file__).parent
        shutil.copytree(tests / "fixtures/view-packs/startup-form", root / "startup-form")
        shutil.copyfile(tests / "lua/scenarios/frontend_music.lua", root / "frontend_music.lua")
        by_operation = view_pack(root, "0.1.0", "operation-music", "frontend-music-request")
        (by_operation / "layout.lua").write_text("""
return {request = function(previous, current, previous_operation, operation)
  assert(current == "menu")
  if previous == "startup" then
    assert(previous_operation == "" and (operation == "welcome" or operation == "notice"))
    return operation == "notice"
  end
  assert(previous == "menu" and previous_operation == "welcome" and operation == "notice")
  return true
end}
""", encoding="utf-8")
        cadence = view_pack(root, "0.1.0", "operation-wake", "frontend-wake")
        (cadence / "layout.lua").write_text("""
return {wake = function(now, animation, opening_clock, music, saving, autosave, world_held, audio_delay,
                        screen, operation)
  assert(screen == "menu")
  if operation == "welcome" then return 400 end
  assert(operation == "notice")
  return 7
end}
""", encoding="utf-8")
        reject = view_pack(root, "0.1.0", "reject-loading", "initial-loading")
        (reject / "layout.lua").write_text('error("rejected loading screen")', encoding="utf-8")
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
        ]
        result = subprocess.run(returning_agent_command(command), env=env, cwd=root, capture_output=True, text=True, timeout=30)
        assert result.returncode == 0, result.stderr
        def snapshot():
            return {p: (p.read_bytes(), p.stat().st_mtime_ns)
                    for folder in [root / "active", root / "preferences"]
                    for p in folder.rglob("*") if p.is_file()}
        before = snapshot()
        for name, expected in [("retired-feature", "menu-music-v1"), ("retired-target", "menu.music")]:
            result = subprocess.run(returning_agent_command(command + ["--pack", str(root / name)]), env=env, cwd=root,
                                    capture_output=True, text=True, timeout=30)
            assert result.returncode == 1 and expected in result.stderr, result.stderr
            assert snapshot() == before
        song = root / "music/bluevalley.uni"
        original = song.read_bytes()
        song.write_bytes(b"invalid module")
        result = subprocess.run(returning_agent_command(command), env=env, cwd=root, capture_output=True, text=True, timeout=30)
        assert result.returncode != 0, result.stderr
        song.write_bytes(original)
        result = subprocess.run(
            returning_agent_command(command),
            env=env | {"SDL_AUDIO_DRIVER": "hacker-elite-invalid"},
            cwd=root,
            capture_output=True,
            text=True,
            check=False,
            timeout=20,
        )
        assert result.returncode != 0
        # The asset-free smoke shell never initializes audio.
        for args in [[app, "--smoke-test"]]:
            result = subprocess.run(
                returning_agent_command(args),
                env=env | {"SDL_AUDIO_DRIVER": "hacker-elite-invalid"},
                cwd=root,
                capture_output=True,
                text=True,
                check=False,
                timeout=20,
            )
            assert result.returncode == 0, result.stderr
        print(
            "Live app music/resources, retired API rejection and asset-free audio independence passed"
        )
