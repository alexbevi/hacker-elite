# SPDX-License-Identifier: GPL-3.0-or-later
"""Check released-link dial targets independently of live map routes."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    connection_fixtures(root, base)
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/desktop_navigation.lua").read_text()
    start = "else host.dial_link(address) end"
    complete = "host.connect_link(page)"
    cases = {
        "silent": (start, "else return nil end"),
        "after": (
            start,
            'else host.dial_link(address); error("discard quick dial") end',
        ),
        "wrong": (start, "else host.dial_link(address); return true end"),
        "duplicate": (
            start,
            "else host.dial_link(address); host.dial_link(address) end",
        ),
        "budget": (start, "else host.dial_link(address); while true do end end"),
        "wrong-address": (start, 'else host.dial_link("127.0.0.1") end'),
        "completion-scope": (start, 'else host.connect_link("about") end'),
        "complete-after": (
            complete,
            'host.connect_link(page); error("discard completion")',
        ),
        "complete-map": (complete, "host.connect_route(page)"),
        "complete-wrong": (complete, "host.connect_link(page); return true"),
        "complete-suppress": (complete, "return nil"),
        "complete-redial": (
            complete,
            "n=n+1; if n==1 then host.dial_link(host.link_address()) else host.connect_link(page) end",
        ),
        "address-scope": (
            "        present(kind)\n",
            "        local x=host.link_address(); present(kind)\n",
        ),
    }
    for name in [*cases, "feature", "requires", "keypad-error"]:
        directory = root / ("quick-" + name)
        custom = gameplay_pack(directory)
        custom["id"] = "org.example.quick"
        custom["dependencies"] = {"org.hackerelite.base": "0.61.0"}
        custom["requires"] += [
            "desktop-map-v1",
            "desktop-navigation-v1",
            "desktop-connection-v1",
        ]
        if name != "feature":
            custom["requires"].append("desktop-quick-link-v1")
        if name == "requires":
            custom["requires"].remove("desktop-connection-v1")
        custom["behaviors"] = {
            "navigation": copy.deepcopy(manifest["behaviors"]["desktop.navigation"])
        }
        custom["behaviors"]["navigation"]["script"] = "scripts/flow.lua"
        custom["replacements"] = {
            "org.hackerelite.base:desktop.navigation": "navigation"
        }
        source = original
        if name in cases:
            before, after = cases[name]
            assert source.count(before) == 1
            source = source.replace(before, after)
        if name == "complete-redial":
            source = "local n=0\n" + source
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        if name == "keypad-error":
            custom["requires"].append("desktop-dialler-v1")
            custom["behaviors"]["dialler"] = copy.deepcopy(
                manifest["behaviors"]["desktop.dialler"]
            )
            custom["behaviors"]["dialler"]["script"] = "scripts/dialler.lua"
            custom["replacements"]["org.hackerelite.base:desktop.dialler"] = "dialler"
            (directory / "scripts/dialler.lua").write_text(
                'return {start=function() host.show(100,100); error("discard keypad") end, advance=function() return nil end}'
            )
        write_json(directory / "manifest.json", custom)


if __name__ == "__main__":
    contract, data, base = (str(Path(arg).resolve()) for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite quick links ") as directory:
        root = Path(directory)
        fixtures(root, Path(base))
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
                "--quick-links",
            ],
            cwd=root,
            capture_output=True,
            encoding="utf-8",
            timeout=280,
            check=False,
        )
        assert "connection-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
