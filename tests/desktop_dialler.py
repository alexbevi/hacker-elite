# SPDX-License-Identifier: GPL-3.0-or-later

"""Check the pack-selected desktop keypad without connecting or retail data."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images
from login_fixture import assert_returning_agent_preferences, login_dataset, returning_agent_command


def fixtures(root, base):
    login_dataset(root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes())
    dialler_images(root)
    shutil.copytree(Path(__file__).parent / "fixtures/view-packs/relay", root / "dialler-relay")
    for name, feature in [("feature", "desktop-dialler-v1"), ("target", None)]:
        directory = root / ("dialler-retired-" + name)
        manifest = gameplay_pack(directory)
        manifest["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            manifest["requires"].append(feature)
        manifest["behaviors"] = {"old.dialler": {
            "script": "scripts/flow.lua", "state_schema": None,
            "exports": {
                "start": {"function": "start", "arguments": ["string"], "result": "nil"},
                "advance": {"function": "advance", "arguments": ["integer"], "result": "nil"},
            },
        }}
        manifest["replacements"] = {"hacker-elite:desktop.dialler": "old.dialler"}
        write_json(directory / "manifest.json", manifest)
        (directory / "scripts/flow.lua").write_text(
            "return {start=function() return nil end, advance=function() return nil end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "dialler-app-profiles"
    profiles.mkdir()
    sentinel = profiles / "preserve.usr"
    sentinel.write_bytes(b"not a profile")
    before = (sentinel.read_bytes(), sentinel.stat().st_mtime_ns)
    preferences = root / "dialler-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences)]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-dialler-v1"), ("target", "desktop.dialler")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("dialler-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == (sentinel.read_bytes(), sentinel.stat().st_mtime_ns)
    assert list(profiles.iterdir()) == [sentinel]
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired dialler API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite desktop dialler ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run([contract, directory, data, base], cwd=root,
                                capture_output=True, encoding="utf-8", check=False, timeout=150)
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), root, data, base)
