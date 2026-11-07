# SPDX-License-Identifier: GPL-3.0-or-later

import subprocess
import sys
import tempfile
from pathlib import Path

from desktop_assets import desktop_assets
from gateway_boot import fixtures as boot_fixtures
from gateway_connection import fixtures as connection_fixtures
from tiff_probe import tiff


def fixtures(root, base):
    connection_fixtures(root, base)
    desktop_assets(root)
    boot_fixtures(root / "boot-fixtures")
    pixels = bytearray(594 * 315 * 3)
    for x, y in [(20, 20), (100, 100), (250, 200), (400, 250)]:
        pixels[(y * 594 + x) * 3] = 255
    (root / "graphics/worldmaplarge_mask_defcon.tif").write_bytes(
        tiff(594, 315, 3, pixels)
    )


if __name__ == "__main__":
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite session startup ") as temp:
        root = Path(temp)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                str(root),
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=150,
            check=False,
        )
        assert "startup-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
