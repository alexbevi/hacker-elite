# SPDX-License-Identifier: GPL-3.0-or-later

from pathlib import Path

from archive_probe import archive
from effect_voices import wav
from font_fixture import font_bytes
from resources_probe import NAMES
from tiff_probe import tiff
from un05 import un05

RETURNING_AGENT_PREFERENCES = b'{"format":"hacker-elite.preferences.v1","game_firsttime":false}'


def login_dataset(root, font=None, *, pointer_images=True):
    for name in NAMES[:6]:
        (root / name).write_bytes(archive([]))
    (root / "music.dat").write_bytes(archive([("music/bluevalley.uni", un05())]))
    (root / "sounds.dat").write_bytes(
        archive(
            [
                (f"sounds/{name}.wav", wav(b"\xc0" * 834))
                for name in [
                    "mouseclick",
                    "newmail",
                    "newmailreverse",
                    "done",
                    "ringout",
                    "phonepickup",
                    *map(str, range(1, 10)),
                ]
            ]
        )
    )
    (root / "fonts.dat").write_bytes(
        archive([("fonts/dungeon.ttf", font_bytes() if font is None else font)])
    )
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
        if pointer_images and i in (1, 2, 3, 4, 6):
            for suffix, rgba in (
                ("_h.tif", bytes([210, 30, 40, 255])),
                ("_c.tif", bytes([20, 220, 50, 255])),
            ):
                members.append(
                    (
                        "graphics/" + name[:-4] + suffix,
                        tiff(width, height, 4, rgba * width * height),
                    )
                )
    (root / "graphics.dat").write_bytes(archive(members))


def returning_agent_command(arguments):
    """Prepare ordinary saved startup state for a bounded login-window check."""
    arguments = list(arguments)
    if "--profiles" in arguments and "--preferences" not in arguments:
        active = Path(arguments[arguments.index("--profiles") + 1])
        directory = active.parent / "login-preferences"
        directory.mkdir(exist_ok=True)
        arguments.extend(["--preferences", str(directory)])
    if "--preferences" in arguments:
        directory = Path(arguments[arguments.index("--preferences") + 1])
        record = directory / "preferences.json"
        if directory.is_dir() and not record.exists() and not record.is_symlink():
            record.write_bytes(RETURNING_AGENT_PREFERENCES)
    return arguments


def assert_returning_agent_preferences(directory):
    record = directory / "preferences.json"
    assert set(directory.iterdir()) == {record}
    assert record.read_bytes() == RETURNING_AGENT_PREFERENCES
