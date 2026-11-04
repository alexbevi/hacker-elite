# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected route mutation, prepared presentation and cue publication."""

import subprocess
import sys
import tempfile
from pathlib import Path

from expanded_map import fixtures

if __name__ == "__main__":
    contract, data, base = (str(Path(value).resolve()) for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite route edits ") as directory:
        root = Path(directory)
        fixtures(root, Path(base), route_edits=True)
        font = Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"
        result = subprocess.run(
            [contract, str(root), data, base, str(font), "--route-edits"],
            cwd=root,
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=280,
        )
        assert "map-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        print("Route edit checks passed")
