# SPDX-License-Identifier: GPL-3.0-or-later

from tiff_probe import tiff


def menu_images(root):
    for name, color in (
        ("menuscreenoption.tif", (40, 60, 80)),
        ("menuscreenoption_h.tif", (80, 120, 160)),
        ("menuscreenoption_c.tif", (160, 60, 40)),
    ):
        path = root / "graphics" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(tiff(16, 16, 3, bytes(color) * 256))
