# SPDX-License-Identifier: GPL-3.0-or-later
"""Authored gateway diagrams and component images; no retail bytes."""

from tiff_probe import tiff


def layout_images(root, index=0, width=200, height=200):
    directory = root / "graphics/gateway"
    directory.mkdir(parents=True, exist_ok=True)
    (directory / f"gateway{index}.tif").write_bytes(tiff(width, height, 3, bytes([10, 20, 30]) * width * height))
    for name, w, h, color in [
        ("cpu", 32, 32, (200, 10, 20)), ("memory", 10, 25, (20, 200, 30)),
        ("security", 32, 32, (90, 20, 180)), ("modem", 50, 20, (220, 100, 10)),
        ("power", 40, 30, (30, 80, 170)),
    ]:
        (directory / f"{name}.tif").write_bytes(tiff(w, h, 3, bytes(color) * w * h))
    for suffix, color in [("", (20, 180, 180)), ("_h", (200, 180, 20)), ("_c", (20, 30, 180))]:
        (root / f"graphics/close{suffix}.tif").write_bytes(tiff(13, 13, 3, bytes(color) * 169))
