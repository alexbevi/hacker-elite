# SPDX-License-Identifier: GPL-3.0-or-later
"""Run both database menus against the same population and account providers."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from social_security_page import database_fixtures
from tiff_probe import tiff
from view_fixture import reload_fixture


def menus(root, binary, data, base):
    database_fixtures(root, base)
    (root / "graphics/software/log.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    reload_fixture(root, "shortcuts", routing=True)
    version = json.loads((base / "manifest.json").read_text())["version"]
    for name, suffix in (("failed-menu", "menu.subtitle"), ("failed-search", "search.subtitle")):
        keys = [f"remote.{site}.{suffix}" for site in ("academic", "social-security")]
        manifest, _ = translation_fixture(root / name, namespace="hacker-elite", locale="en",
            messages={key: message("\U0010ffff") for key in keys}, replaces=keys)
        manifest["dependencies"]["hacker-elite"] = version
        write_json(root / name / "manifest.json", manifest)

    tests = Path(__file__).resolve().parent
    command = [binary, root, data, base, tests / "fixtures/calendar-fallback.ttf",
               tests / "fixtures/view-packs", tests / "lua/scenarios/database_menu.lua"]
    if "--case" in sys.argv:
        command.extend(["--case", sys.argv[sys.argv.index("--case") + 1]])
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert "scenario-private-key" not in result.stdout + result.stderr
    print(result.stdout, end="")
    if result.returncode:
        raise RuntimeError(result.stderr)
    if "--capture" in sys.argv:
        out = Path(sys.argv[sys.argv.index("--capture") + 1])
        out.mkdir(parents=True, exist_ok=True)
        for frame in root.glob("*.bmp"):
            shutil.copyfile(frame, out / frame.name)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="hacker élite database menus ") as directory:
        menus(Path(directory), *(Path(value).resolve() for value in sys.argv[1:4]))
