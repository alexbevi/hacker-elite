# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path
import subprocess
import sys
import tempfile

from font_fixture import font_bytes


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    data = Path(sys.argv[2]).resolve()
    fallback = Path(__file__).resolve().parent / "fixtures" / "fallback.ttf"
    with tempfile.TemporaryDirectory(
        prefix="hacker élite Unicode pixels "
    ) as directory:
        primary = Path(directory) / "rectangles.ttf"
        primary.write_bytes(font_bytes())
        subprocess.run(
            [str(executable), str(data), str(primary), str(fallback), *sys.argv[3:]],
            check=True,
            timeout=20,
        )
