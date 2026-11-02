# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile

from login_fixture import login_dataset


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="hacker élite login ") as temporary:
        root = Path(temporary)
        login_dataset(root)
        subprocess.run(
            [str(executable), str(root), *sys.argv[2:]], check=True, timeout=15
        )
