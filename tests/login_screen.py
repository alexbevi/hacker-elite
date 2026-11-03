# SPDX-License-Identifier: GPL-3.0-or-later

import subprocess
import sys
import tempfile
from pathlib import Path

from login_fixture import login_dataset
from login_loading import VARIANTS, custom

if __name__ == "__main__":
    contract, data, base, fallback = (str(Path(p).resolve()) for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="hacker élite screen ") as temporary:
        root = Path(temporary)
        login_dataset(
            root, (Path(__file__).parent / "fixtures/pseudo-primary.ttf").read_bytes()
        )
        (root / "active").mkdir()
        (root / "retired").mkdir()
        (root / "active/Agent.usr").write_bytes(b"opaque agent profile\0\xff")
        custom(root / "bad", VARIANTS["module"])
        subprocess.run(
            [contract, str(root), data, base, fallback],
            cwd=root,
            timeout=60,
            check=True,
        )
