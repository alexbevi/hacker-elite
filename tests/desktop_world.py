# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise accepted and rejected world results through the real Desktop."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as desktop_fixtures
from links import scroll_images


def fixtures(root, base):
    desktop_fixtures(root, base)
    scroll_images(root)
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))[
        "messages"
    ]
    for name, entries in [
        ("bad-status", {"desktop.status.rating.uplink.beginner": "\U0010ffff"}),
        (
            "bad-finance",
            {
                "desktop.finance.total": "{balance,plural,=3000 {Balance : 3000 credits} other {\U0010ffff}}"
            },
        ),
    ]:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key]["text"] = value
        directory = root / name
        pack, _ = translation_fixture(
            directory,
            namespace="org.hackerelite.base",
            locale="en",
            messages=messages,
            replaces=list(entries),
        )
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["org.hackerelite.base"] = "0.114.0"
        write_json(directory / "manifest.json", pack)


if __name__ == "__main__":
    contract, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--example") + 1]).resolve()
        if "--example" in sys.argv
        else Path(__file__).resolve().parent.parent / "examples/packs/org.example.mail"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite desktop world ") as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run(
            [
                str(contract),
                str(root),
                str(data),
                str(base),
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                str(example),
            ],
            cwd=root,
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=180,
            check=False,
        )
        assert "world-ui-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
