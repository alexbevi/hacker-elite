# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected disconnect transaction and gateway acknowledgement."""

import subprocess
import sys
import tempfile
from pathlib import Path

from map_handoff import fixtures as desktop_fixtures


def fixtures(root, base):
    desktop_fixtures(root, base)
    from navigation_fixture import translations
    translations(root, base, "map-handoff-disconnect-", [
        ("custom", {"desktop.gateway.disconnected.body": "Café", "desktop.gateway.ok": "Done"}),
        ("bad-body", {"desktop.gateway.disconnected.body": "\U0010ffff"}),
        ("bad-tip", {"desktop.gateway.disconnected.tooltip": "\U0010ffff"}),
    ])


if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite disconnect ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                "--disconnect",
            ],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=280,
        )
        assert "handoff-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        print("Disconnect checks passed")
