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


def write_gateway_catalog(root):
    (root / "data").mkdir(exist_ok=True)
    (root / "data/gatewaydefs.txt").write_text(
        "Columns\nnumgateways 1\nGateway ALPHA       \n0 4 4 0 2 7 200 200 Test\n"
        "cpu 1 2 3 4 5 6 7 8\nmem 1 2 3 4 5 6 7 8\nsec 1 2 3 4\nmodem 1 2\npower 3 4\n",
        encoding="ascii",
    )
