# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected shared-control clicks with synthetic PCM and live frontend inputs."""

import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from effect_voices import wav
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset
from login_help_fixture import custom_help


def fixtures(root):
    login_dataset(
        root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
    )
    scene_images(root)
    dialler_images(root)
    (root / "active").mkdir()
    (root / "prefs").mkdir()
    (root / "sounds").mkdir()
    tone = wav(struct.pack("<h", 16384) * 66150, bits=16)
    for name in ["mouseclick", "custom"]:
        (root / "sounds" / (name + ".wav")).write_bytes(tone)
    (root / "sounds/broken.wav").write_bytes(b"broken")
    sources = {
        "custom": 'host.click_sound("sounds/custom.wav",0.5)',
        "silent": "",
        "missing": 'host.click_sound("sounds/missing.wav",0.25)',
        "corrupt": 'host.click_sound("sounds/broken.wav",0.25)',
        "double": 'host.click_sound("sounds/custom.wav",0.5);host.click_sound("sounds/custom.wav",0.25)',
        "error": 'host.click_sound("sounds/custom.wav",0.5);error("private-click-rule")',
        "traversal": 'host.click_sound("../custom.wav",0.5)',
        "absolute": 'host.click_sound("/custom.wav",0.5)',
        "nan": 'host.click_sound("sounds/custom.wav",0/0)',
        "large": 'host.click_sound("sounds/custom.wav",1.1)',
        "integer": 'host.click_sound("sounds/custom.wav",1)',
        "budget": "while true do end",
        "result": "do return 1 end",
        "host": "host.read_file()",
        "module": "",
        "feature": "",
        "schema": "",
        "signature": "",
    }
    for name, body in sources.items():
        pack = root / name
        m = gameplay_pack(pack)
        m["id"] = "org.example.click"
        m["dependencies"] = {"org.hackerelite.base": "0.39.0"}
        m["requires"].append("ui-click-v1")
        m["behaviors"] = {
            "click": {
                "script": "scripts/flow.lua",
                "state_schema": None,
                "exports": {
                    "configure": {
                        "function": "configure",
                        "arguments": [],
                        "result": "nil",
                    }
                },
            }
        }
        m["replacements"] = {"org.hackerelite.base:ui.click": "click"}
        if name == "feature":
            m["requires"].remove("ui-click-v1")
        if name == "schema":
            m["behaviors"]["click"]["state_schema"] = 1
        if name == "signature":
            m["behaviors"]["click"]["exports"]["configure"]["arguments"] = ["boolean"]
        write_json(pack / "manifest.json", m)
        source = "return {configure=function() " + body + ";return nil end}"
        if name == "module":
            source = 'host.click_sound("sounds/custom.wav",0.5);' + source
        (pack / "scripts/flow.lua").write_text(source, encoding="utf-8")
    custom_help(
        root / "quiet-help",
        "return {start=function() return nil end,advance=function() return nil end}",
    )


if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    with tempfile.TemporaryDirectory(prefix="hacker élite click ") as temporary:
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
        cmd = [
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
            str(root / "prefs"),
            "--startup",
            "login",
            "--pack",
            str(root / "quiet-help"),
        ]
        for name in [None, "custom", "silent", "missing", "corrupt", "module", "error"]:
            result = subprocess.run(
                cmd + (["--pack", str(root / name)] if name else []),
                env=env,
                cwd=root,
                capture_output=True,
                text=True,
                timeout=25,
                check=False,
            )
            assert (result.returncode == 0) == (name not in ["module", "error"]), (
                name,
                result.stderr,
            )
            assert "private-click-rule" not in result.stdout + result.stderr
            assert result.stderr.count("Click sound unavailable") == int(
                name in ["missing", "corrupt"]
            )
        print(
            "Live default/custom/silent/unavailable click configuration and sanitized failures passed"
        )
