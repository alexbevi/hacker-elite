# SPDX-License-Identifier: GPL-3.0-or-later

"""Selected shared-control clicks with synthetic PCM and live frontend inputs."""

import os
import struct
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

from archive_probe import archive
from catalog_fixture import write_json
from effect_voices import wav
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images, scene_images
from login_fixture import login_dataset, returning_agent_command
from login_text_fixture import quiet_help
from view_fixture import view_pack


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
    (root / "sounds/replacement.wav").write_bytes(wav(struct.pack("<h", 8192) * 66150, bits=16))
    # Remove the archived click so a missing loose sample cannot fall back to it.
    with zipfile.ZipFile(root / "sounds.dat") as reader:
        entries = [(name, reader.read(name)) for name in reader.namelist()
                   if name != "sounds/mouseclick.wav"]
    (root / "sounds.dat").write_bytes(archive(entries))
    for name in ["feature", "target"]:
        pack = root / ("retired-" + name)
        manifest = gameplay_pack(pack)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if name == "feature":
            manifest["requires"].append("ui-click-v1")
        else:
            manifest["replacements"] = {"hacker-elite:ui.click": "sample.flow"}
        write_json(pack / "manifest.json", manifest)
    quiet_help(root / "quiet-help")
    for name, configure in (
        ("custom-press-feedback", 'host.cue("custom.wav", 80); return nil'),
        ("silent-press-feedback", "return nil"),
        ("reload-press-feedback", 'host.cue("mouseclick.wav", 25); return nil'),
        ("invalid-press-feedback", 'host.cue("custom.wav", 80); error("Reject staged cue")'),
    ):
        pack = view_pack(root, "0.1.0", name, "frontend-press-feedback")
        (pack / "layout.lua").write_text(
            f"return {{ configure = function() {configure} end }}\n", encoding="utf-8"
        )


if __name__ == "__main__":
    contract, app, data, base = [str(Path(x).resolve()) for x in sys.argv[1:5]]
    scenario = Path(__file__).parent / "lua/scenarios/press_feedback.lua"
    with tempfile.TemporaryDirectory(prefix="hacker élite click ") as temporary:
        root = Path(temporary)
        fixtures(root)
        (root / "press_feedback.lua").write_bytes(scenario.read_bytes())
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
            "--pack",
            str(root / "quiet-help"),
        ]
        def launch(extra=()):
            return subprocess.run(returning_agent_command(cmd + list(extra)), env=env, cwd=root,
                                  capture_output=True, text=True, timeout=25, check=False)

        result = launch()
        assert result.returncode == 0 and "Click sound unavailable" not in result.stderr, result.stderr
        def snapshot():
            return {p: (p.read_bytes(), p.stat().st_mtime_ns)
                    for folder in [root / "active", root / "prefs"]
                    for p in folder.rglob("*") if p.is_file()}
        before = snapshot()
        for name, expected in [("feature", "ui-click-v1"), ("target", "ui.click")]:
            result = launch(["--pack", str(root / ("retired-" + name))])
            assert result.returncode == 1 and expected in result.stderr, result.stderr
            assert snapshot() == before
        sample = root / "sounds/mouseclick.wav"
        original = sample.read_bytes()
        for missing in [False, True]:
            if missing:
                sample.unlink()
            else:
                sample.write_bytes(b"invalid WAV")
            result = launch()
            assert result.returncode == 0, result.stderr
            assert result.stderr.count("Click sound unavailable") == 1, result.stderr
            sample.write_bytes(original)
        print("Live selected clicks, unavailable samples and retired API rejection passed")
