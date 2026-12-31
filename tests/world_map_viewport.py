# SPDX-License-Identifier: GPL-3.0-or-later
import subprocess
import sys
import tempfile
from pathlib import Path

from archive_probe import archive
from resources_probe import NAMES
from tiff_probe import tiff


def dataset(root):
    root.mkdir()
    for name in NAMES[:6]:
        (root / name).write_bytes(archive([]))
    (root / "graphics").mkdir()


def main():
    contract, pan_script = (str(Path(arg).resolve()) for arg in sys.argv[1:3])
    with tempfile.TemporaryDirectory(prefix="hacker élite viewport ") as directory:
        parent = Path(directory)
        for defcon in (False, True):
            selected = "worldmaplarge_defcon" if defcon else "worldmaplarge"
            other = "worldmaplarge" if defcon else "worldmaplarge_defcon"
            colours = (
                [(40, 20, 80), (60, 30, 100), (80, 40, 120), (100, 50, 140)]
                if defcon
                else [(100, 20, 10), (20, 100, 30), (30, 40, 120), (120, 100, 20)]
            )
            root = parent / selected
            dataset(root)
            # The map uses encoded RGB regardless of the stored alpha byte.
            pixels = bytes(
                value
                for y in range(8)
                for x in range(8)
                for value in (*colours[(y // 4) * 2 + x // 4], 0)
            )
            (root / f"graphics/{selected}.tif").write_bytes(tiff(8, 8, 4, pixels))
            (root / f"graphics/{other}.tif").write_bytes(b"invalid unselected map")
            variant = "defcon" if defcon else "ordinary"
            subprocess.run(
                [contract, str(root), variant, "draw", pan_script],
                cwd=parent,
                check=True,
                timeout=40,
            )
            for failure in ("missing", "corrupt"):
                rejected = parent / f"{selected}-{failure}"
                dataset(rejected)
                (rejected / f"graphics/{other}.tif").write_bytes(
                    tiff(1, 1, 3, bytes(colours[0]))
                )
                if failure == "corrupt":
                    (rejected / f"graphics/{selected}.tif").write_bytes(b"bad TIFF")
                subprocess.run(
                    [contract, str(rejected), variant, "reject", pan_script],
                    cwd=parent,
                    check=True,
                    timeout=10,
                )


if __name__ == "__main__":
    main()
