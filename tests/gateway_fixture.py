# SPDX-License-Identifier: GPL-3.0-or-later

from tiff_probe import tiff


def map_images(root):
    for name, color in (
        ("worldmaplarge_defcon.tif", (20, 40, 60)),
        ("worldmaplarge.tif", (80, 90, 100)),
    ):
        path = root / "graphics" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(tiff(2, 2, 3, bytes(color) * 4))
