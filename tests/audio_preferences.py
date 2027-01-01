# SPDX-License-Identifier: GPL-3.0-or-later

"""Saved audio controls, independent fields, startup and live mixing."""

import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from effect_voices import wav
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset, returning_agent_command
from login_text_fixture import quiet_help
from un05 import un05
from view_fixture import view_pack

DEFAULTS = {
    "music_volume": 192,
    "effects_volume": 192,
    "muted": False,
    "music_enabled": True,
}


def storage(probe):
    with tempfile.TemporaryDirectory(prefix="hacker élite audio preferences ") as temp:
        root = Path(temp)
        path = root / "preferences.json"

        def run(*args, code=0, **kwargs):
            result = subprocess.run(
                [probe, *map(str, args)],
                capture_output=True,
                text=True,
                timeout=10,
                check=False,
                **kwargs,
            )
            assert result.returncode == code, result.stderr + result.stdout
            return json.loads(result.stdout) if result.stdout else None

        def snapshot():
            return path.read_bytes(), path.stat().st_mtime_ns

        assert run("--audio", root) == {"first_time": None, "audio": DEFAULTS}
        assert not path.exists()
        changed = run("--audio", root, 256, 128, "false", "true")
        assert changed["changed"] and changed["first_time"] is None
        record = json.loads(path.read_text())
        assert (
            record["format"] == "hacker-elite.preferences.v2"
            and record["game_firsttime"] is None
        )
        run("--first-time", root, "true")
        assert run("--audio", root)["audio"] == changed["audio"]
        assert run(root) == {"first_time": True}
        before = snapshot()
        assert not run("--audio", root, 256, 128, "false", "true")["changed"]
        assert not run("--first-time", root, "true")["changed"]
        assert snapshot() == before
        run("--audio", root, 128, 0, "true", "false")
        assert run(root) == {"first_time": True}

        path.write_text(
            '{"format":"hacker-elite.preferences.v1","game_firsttime":false}'
        )
        before = snapshot()
        assert run("--audio", root) == {"first_time": False, "audio": DEFAULTS}
        assert snapshot() == before
        assert run("--audio", root, 192, 192, "false", "true")["changed"]
        assert json.loads(path.read_text())["format"] == "hacker-elite.preferences.v2"
        assert run(root) == {"first_time": False}
        valid = path.read_bytes()
        before = snapshot()
        if os.name == "posix":
            import resource
            import signal

            def limit():
                signal.signal(signal.SIGXFSZ, signal.SIG_IGN)
                resource.setrlimit(resource.RLIMIT_FSIZE, (8, 8))

            assert run(
                "--audio", root, 0, 256, "true", "false", code=1, preexec_fn=limit
            ) == {"error": "io"}
            assert snapshot() == before and not list(root.glob(".he-preferences-*"))
        for value in ["-1", "257", "1.5", "nan", "2147483648", ""]:
            run("--audio", root, value, 256, "false", "true", code=2)
            assert snapshot() == before
        run("--audio", root, 256, 256, "false", "1", code=2)
        assert snapshot() == before
        template = json.loads(valid)
        invalid = [b"\xff", b"{", b"x" * 4097]
        for field, value in [
            ("music_volume", -1),
            ("music_volume", 257),
            ("music_volume", 1.0),
            ("effects_volume", True),
            ("muted", 0),
            ("music_enabled", None),
            ("extra", 0),
        ]:
            candidate = json.loads(valid)
            candidate["audio"][field] = value
            invalid.append(json.dumps(candidate).encode())
        for field in template["audio"]:
            candidate = json.loads(valid)
            del candidate["audio"][field]
            invalid.append(json.dumps(candidate).encode())
        for field, value in [
            ("format", "hacker-elite.preferences.v3"),
            ("game_firsttime", 1),
            ("audio", None),
        ]:
            candidate = json.loads(valid)
            candidate[field] = value
            invalid.append(json.dumps(candidate).encode())
        invalid.append(
            valid.replace(b'"music_volume":192', b'"music_volume":192,"music_volume":0')
        )
        for data in invalid:
            path.write_bytes(data)
            before = snapshot()
            assert run("--audio", root, code=1) == {"error": "invalid"}
            assert run("--audio", root, 0, 0, "false", "true", code=1) == {
                "error": "invalid"
            }
            assert run("--first-time", root, "true", code=1) == {"error": "invalid"}
            assert snapshot() == before
        path.write_bytes(valid)
        run("--audio", root, 0, 256, "true", "false")
        assert run(root) == {"first_time": False}
    print(
        "Audio defaults, v1 read/v2 upgrade, unset first-time, independent writes, strict rejection and retry passed"
    )


def fixtures(root):
    login_dataset(
        root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
    )
    scene_images(root)
    dialler_images(root)
    (root / "active").mkdir()
    (root / "sounds").mkdir()
    (root / "sounds/tone.wav").write_bytes(
        wav(struct.pack("<h", 16384) * 132300, bits=16)
    )
    (root / "music").mkdir()
    (root / "music/bluevalley.uni").write_bytes(un05(True))
    quiet_help(root / "quiet-help")
    tests = Path(__file__).parent
    shutil.copyfile(tests / "lua/scenarios/options.lua", root / "options.lua")
    shutil.copytree(tests / "fixtures/view-packs/settings", root / "settings")
    presets = view_pack(root, "0.1.0", "window-presets", "options-resolutions")
    for filename, declarations in (
        ("layout.lua", "host.preset(1024, 768); host.preset(1120, 740)"),
        ("replacement.lua", "host.preset(1400, 820)"),
        ("invalid.lua", "host.preset(1400, 820); host.preset(1400, 820)"),
    ):
        (presets / filename).write_text(
            f"return {{compose = function() {declarations}; return nil end}}\n", encoding="utf-8")
    fonts = view_pack(root, "0.1.0", "font-presets", "login-font-preset")
    for filename, large in (
        ("layout.lua", "8, 9, 13"),
        ("replacement.lua", "7, 8, 13"),
        ("invalid.lua", "0, 11, 15"),
    ):
        (fonts / filename).write_text(f"""
local sizes = {{{{6, 7, 11}}, {{7, 8, 12}}, {{{large}}}}}
local function select(preset)
    host.points(table.unpack(sizes[preset + 1]))
    return nil
end
return {{select = select}}
""", encoding="utf-8")


if __name__ == "__main__":
    contract, probe, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:6]]
    storage(probe)
    with tempfile.TemporaryDirectory(
        prefix="hacker élite audio settings runtime "
    ) as temp:
        root = Path(temp)
        fixtures(root)
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(root), data, base],
            cwd=root,
            env=env,
            capture_output=True,
            text=True,
            timeout=120,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        print(result.stdout, end="")
        config = root / "installed-prefs"
        config.mkdir()
        subprocess.run([probe, "--first-time", str(config), "false"], check=True, capture_output=True)
        for muted, enabled in [(False, True), (True, True), (False, False)]:
            subprocess.run(
                [
                    probe,
                    "--audio",
                    str(config),
                    "128",
                    "64",
                    str(muted).lower(),
                    str(enabled).lower(),
                ],
                cwd=root,
                capture_output=True,
                timeout=10,
                check=True,
            )
            before = (config / "preferences.json").read_bytes()
            result = subprocess.run(
                returning_agent_command([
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
                    str(config),
                    "--pack",
                    str(root / "quiet-help"),
                ]),
                cwd=root,
                env=env,
                capture_output=True,
                text=True,
                timeout=25,
                check=False,
            )
            assert result.returncode == 0, result.stdout + result.stderr
            assert (config / "preferences.json").read_bytes() == before
        print(
            "Installed app starts/closes with configured volumes, global mute and music disable without preference writes"
        )
