# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise default data/runtime discovery through the real application."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

from archive_probe import archive
from desktop import fixtures

app, contract, base = [str(Path(arg).resolve()) for arg in sys.argv[1:4]]
no_video = os.environ | {"SDL_VIDEO_DRIVER": "hacker-elite-invalid"}
help_text = subprocess.run([app, "--help"], env=no_video, capture_output=True, text=True, timeout=10)
assert help_text.returncode == 0 and "--play" in help_text.stderr, help_text.stderr
for option in ["--preview", "--text-preview", "--unicode-preview", "--login-preview", "--blend", "--scale", "--alpha"]:
    assert option not in help_text.stderr
    rejected = subprocess.run([app, option], env=no_video, capture_output=True, text=True, timeout=10)
    assert rejected.returncode == 2 and "Usage:" in rejected.stderr, rejected.stderr
with tempfile.TemporaryDirectory(prefix="hacker élite default launch ") as folder:
    root = Path(folder)
    subprocess.run([contract, str(root)], check=True, timeout=10)
    if "--native" not in sys.argv:
        missing = subprocess.run([app], cwd=root, capture_output=True, encoding="utf-8", timeout=10)
        assert missing.returncode == 1 and "./game-data" in missing.stderr, missing.stderr
        assert not (root / "game-data").exists()
    data = root / "game-data"
    data.mkdir()
    fixtures(data, Path(base))
    for variant in ["macos", "windows-linux"]:
        if variant == "windows-linux":
            for name in ["patch.dat", "patch2.dat", "patch3.dat"]:
                (data / name).write_bytes(archive([]))
        profiles = root / (variant + "-profiles")
        preferences = root / (variant + "-preferences")
        profiles.mkdir()
        preferences.mkdir()
        args = [app, "--smoke-test", "--play", "--profiles", str(profiles), "--preferences", str(preferences),
                "--startup", "login", "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
        for mode in ["--play", "--run-tutorial"]:
            args[2] = mode
            result = subprocess.run(args, cwd=root, capture_output=True, encoding="utf-8", timeout=40)
            assert result.returncode == 0 and not result.stderr, result.stderr
            assert not list(profiles.iterdir()) and not list(preferences.iterdir())
    shell = subprocess.run([app, "--smoke-test"], cwd=root, capture_output=True, encoding="utf-8", timeout=10)
    assert shell.returncode == 0 and not shell.stderr, shell.stderr
    print("Default game startup passed for both resource layouts; explicit smoke shell passed")
