# SPDX-License-Identifier: GPL-3.0-or-later
"""Check prepared world publication using authored queues and installed rules."""

import subprocess
import sys
import tempfile
from pathlib import Path

from world_mail import fixtures

if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--example") + 1]).resolve()
        if "--example" in sys.argv
        else Path(__file__).resolve().parent.parent / "examples/packs/org.example.mail"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite world mail ") as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example)],
            capture_output=True,
            text=True,
            timeout=150,
            check=False,
        )
        assert "mail-private-marker" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
