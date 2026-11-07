# SPDX-License-Identifier: GPL-3.0-or-later
"""Gateway/boot cue delivery, publication failures and retained retries."""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop import behavior_pack
from effect_voices import wav
from session_startup import fixtures as startup_fixtures


def fixtures(root, base):
    startup_fixtures(root, base)
    (root / "sounds").mkdir()
    (root / "sounds/custom.wav").write_bytes(
        wav(struct.pack("<h", 16384) * 66150, bits=16)
    )
    cases = {
        "custom": (
            'host.cache_sound("sounds/custom.wav");'
            'host.play_sound("sounds/custom.wav",0.5)'
        ),
        "silent": "",
        "error": 'host.play_sound("sounds/custom.wav",0.5);error("private-gateway-sound")',
        "traversal": 'host.play_sound("../custom.wav",0.5)',
        "integer": 'host.play_sound("sounds/custom.wav",1)',
        "nan": 'host.play_sound("sounds/custom.wav",0/0)',
        "overflow": 'for i=1,17 do host.cache_sound("sounds/custom.wav") end',
        "result": 'host.play_sound("sounds/custom.wav",0.5);do return true end',
        "missing-feature": 'host.play_sound("sounds/custom.wav",0.5)',
        "later-error": 'host.play_sound("sounds/custom.wav",0.5);host.wait(1)',
        "pending": "host.wait(1)",
        "advance-cue": "host.wait(1)",
        "module": "",
        "complete": 'host.play_sound("sounds/custom.wav",0.5);host.request_completion()',
    }
    for context, feature, target in [
        ("boot", "gateway-boot-v1", "session.boot"),
    ]:
        for name, start in cases.items():
            advance = "return nil"
            if name == "later-error":
                advance = 'host.play_sound("sounds/custom.wav",0.5);error("private-gateway-sound")'
            if name == "advance-cue":
                advance = 'host.play_sound("sounds/custom.wav",0.5);return nil'
            if name == "pending":
                advance = 'for i=1,16 do host.cache_sound("sounds/custom.wav") end;host.wait(1);return nil'
            source = (
                f"return {{start=function() {start};return nil end,"
                f"advance=function() {advance} end}}"
            )
            if name == "module":
                source = 'host.cache_sound("sounds/custom.wav");' + source
            pack = root / f"{context}-sound-{name}"
            manifest = behavior_pack(
                pack,
                "org.hackerelite.base:" + target,
                feature,
                {"start": [], "advance": []},
                source,
            )
            manifest["requires"] += (
                ["initial-loading-v1", "initial-loading-sounds-v1"]
                if name == "missing-feature"
                else [feature.replace("-v1", "-sounds-v1")]
            )
            write_json(pack / "manifest.json", manifest)


if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(
        prefix="hacker élite gateway sounds "
    ) as temporary:
        root = Path(temporary)
        fixtures(root, Path(base))
        env = os.environ | {"SDL_AUDIO_DRIVER": "dummy"}
        result = subprocess.run(
            [contract, str(root), data, base],
            env=env,
            cwd=root,
            capture_output=True,
            text=True,
            timeout=120,
            check=False,
        )
        assert result.returncode == 0, result.stdout + result.stderr
        assert "private-gateway-sound" not in result.stdout + result.stderr
        print(result.stdout, end="")
        # The contract drives gateway/boot through Frontend. This separate shell
        # check confirms app startup/close with the selected boot pack.
        preferences = root / "gateway-sounds-app-preferences"
        preferences.mkdir()
        for context in ["boot"]:
            result = subprocess.run(
                [
                    app,
                    "--smoke-test",
                    "--login",
                    "macos",
                    str(root),
                    data,
                    base,
                    "--profiles",
                    str(root / "active"),
                    "--startup",
                    "login",
                    "--preferences",
                    str(preferences),
                    "--pack",
                    str(root / f"{context}-sound-custom"),
                ],
                env=env,
                cwd=root,
                capture_output=True,
                text=True,
                timeout=25,
                check=False,
            )
            assert result.returncode == 0, result.stdout + result.stderr
        print("App startup/close with selected boot pack passed")
