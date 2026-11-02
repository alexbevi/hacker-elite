# SPDX-License-Identifier: GPL-3.0-or-later

from archive_probe import archive
from font_fixture import font_bytes
from resources_probe import NAMES
from tiff_probe import tiff


def login_dataset(root):
    for name in NAMES[:6]:
        (root / name).write_bytes(archive([]))
    (root / "fonts.dat").write_bytes(archive([("fonts/dungeon.ttf", font_bytes())]))
    images = [
        ("mainmenu/uplinklogo.tif", 340, 60),
        ("mainmenu/newgame.tif", 40, 40),
        ("mainmenu/loadgame.tif", 40, 40),
        ("mainmenu/options.tif", 40, 40),
        ("mainmenu/exitgame.tif", 40, 40),
        ("userid.tif", 220, 120),
        ("proceed.tif", 80, 15),
    ]
    members = [
        (
            "graphics/theme.txt",
            b"NAME: Synthetic\nAUTHOR: Tests\nCOMMENT: Original fixture\n"
            b"Background 0.1 0.2 0.3\nTitleText 1 0.25 0\n"
            b"DefaultText 0 1 0.5\nPasswordBoxBackground 0.5 0 0.75\n",
        )
    ]
    for i, (name, width, height) in enumerate(images):
        color = bytes([30 + i * 20, 40 + i * 10, 50 + i * 15, 15])
        members.append(
            ("graphics/" + name, tiff(width, height, 4, color * width * height))
        )
    (root / "graphics.dat").write_bytes(archive(members))
    text = root / "preview text.txt"
    text.write_bytes(b"A\nA\nA\nA\nA\n" + b"A" * 50 + b"\nA\nA\nA\n")
    return text
