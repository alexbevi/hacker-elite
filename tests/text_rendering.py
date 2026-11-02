# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile

from font_fixture import font_bytes


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    with tempfile.TemporaryDirectory(prefix="hacker élite text ") as temporary:
        font = Path(temporary) / "rectangles.ttf"
        font.write_bytes(font_bytes())
        subprocess.run(
            [str(executable), str(font), *sys.argv[2:]], check=True, timeout=10
        )
