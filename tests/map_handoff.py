# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise map mode publication with authored resources and selected providers."""

import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from expanded_map import fixtures as map_fixtures


def fixtures(root, base):
    map_fixtures(root, base)
    target = root / "map-handoff-expanded-invalid"
    target.mkdir()
    manifest, _, _ = catalog_fixture(target)
    key = "map.expanded.save.label"
    manifest.update({
        "id": "org.example.handoff-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {}, "dependencies": {"hacker-elite": "0.1.0"},
        "translations": [{"namespace": "hacker-elite", "locale": "en", "path": "locales/en.json", "replaces": [key]}],
    })
    write_json(target / "manifest.json", manifest)
    write_json(target / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {key: message("\U0010ffff")}})


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite map handoff ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        tests = Path(__file__).parent.resolve()
        shutil.copyfile(tests / "lua/scenarios/expanded_map.lua", root / "expanded_map.lua")
        shutil.copytree(tests / "fixtures/view-packs/alternate-map", root / "map-handoff-alternate")
        font = tests / "fixtures/calendar-fallback.ttf"
        result = subprocess.run(
            [contract, str(root), data, base, str(font)],
            cwd=root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            check=False,
            timeout=280,
        )
        assert "handoff-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
