# SPDX-License-Identifier: GPL-3.0-or-later
"""Check Lua address selection, snapshots and failure publication."""
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures


def fixtures(root, base):
    desktop_fixtures(root, base)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/mail_pickers.lua", root / "mail_pickers.lua")
    cases = [
        ("translation", {"desktop.compose.address.contact": "Choix e\u0301 {value}",
                         "desktop.compose.address.empty": "Aucun contact e\u0301"}),
        ("bad-row", {"desktop.compose.address.contact": "\U0010ffff {value}"}),
        ("bad-tooltip", {"desktop.compose.address.tooltip": "\U0010ffff"}),
        ("choose-bad-glyph", {"desktop.compose.address.contact": "{value,select,other {Recipient}}"}),
    ]
    original = json.loads((base / "locales/en.json").read_text(encoding="utf-8"))["messages"]
    for name, entries in cases:
        messages = {key: copy.deepcopy(original[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ('address-' + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite address ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run([contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
                                cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False)
        assert "address-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        sys.exit(result.returncode)
