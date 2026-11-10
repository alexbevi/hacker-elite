# SPDX-License-Identifier: GPL-3.0-or-later
"""Check released-link dial targets independently of live map routes."""

import subprocess
import sys
import tempfile
from pathlib import Path

from desktop_connection import fixtures as connection_fixtures


def fixtures(root, base):
    connection_fixtures(root, base)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite quick links ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                "--quick-links",
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=280,
            check=False,
        )
        assert "connection-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
