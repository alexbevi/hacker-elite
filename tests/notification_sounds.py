# SPDX-License-Identifier: GPL-3.0-or-later
"""Check fixed notification cues, publication and shared audio execution."""
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import catalog_fixture, message, write_json
from desktop import fixtures as desktop_fixtures
from effect_voices import wav


def fixtures(root, base):
    desktop_fixtures(root, base)
    for key in ["newmail", "custom"]:
        (root / f"sounds/{key}.wav").write_bytes(wav(struct.pack("<h", 16384) * 66150, bits=16))
    target = root / "arrival-bad-mission"
    target.mkdir()
    manifest, _, _ = catalog_fixture(target)
    key = "session.mission.test.description"
    manifest.update({
        "id": "org.example.arrival-text", "requires": ["catalogs-v1", "translations-v1"],
        "default_locale": None, "catalogs": {},
        "dependencies": {"org.hackerelite.base": "0.196.0"},
        "translations": [{"namespace": "org.hackerelite.base", "locale": "en",
                          "path": "locales/en.json", "replaces": [key]}],
    })
    write_json(target / "manifest.json", manifest)
    write_json(target / "locales/en.json", {
        "format_version": 1, "locale": "en", "messages": {key: message("\U0010ffff")},
    })


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite notification sounds ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, env=os.environ | {"SDL_AUDIO_DRIVER": "dummy"}, capture_output=True,
                                text=True, timeout=280, check=False)
        assert not any(value in result.stdout + result.stderr for value in ["notification-private-key", "arrival-private-key"])
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
