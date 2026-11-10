# SPDX-License-Identifier: GPL-3.0-or-later
"""Check map dialling and prepared public-server routing with authored data."""

import subprocess
import sys
import tempfile
from pathlib import Path

from initial_loading import dialler_images
from map_handoff import fixtures as map_fixtures
from public_server_menu_fixture import menu_images


def fixtures(root, base):
    map_fixtures(root, base)
    dialler_images(root)
    menu_images(root)
    from navigation_fixture import translations
    translations(root, base, "connect-", [
        ("public-glyph", {"public-server.about.body": "\U0010ffff"}),
    ])


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(
        prefix="hacker élite live connection "
    ) as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            check=False,
            timeout=280,
        )
        assert "connection-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
