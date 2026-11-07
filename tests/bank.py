# SPDX-License-Identifier: GPL-3.0-or-later
"""Account dial, bank menu ownership and selected-provider publication checks."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from gameplay_pack_fixture import gameplay_pack
from initial_loading import dialler_images
from map_handoff import fixtures as desktop_fixtures
from public_server_menu_fixture import menu_images


def fixtures(root, base):
    desktop_fixtures(root, base)
    dialler_images(root)
    menu_images(root)
    manifest = json.loads((base / "manifest.json").read_text())
    menu = (base / "scripts/bank_menu.lua").read_text()
    nav = (base / "scripts/desktop_navigation.lua").read_text()
    sources = {
        "start-error": menu.replace(
            "        return nil", '        error("discard menu")', 1
        ),
        "start-silent": "return {start=function() return nil end,activate=function(action) return nil end}",
        "duplicate-row": menu.replace("host.option(action,", 'host.option("account",'),
        "custom": menu.replace(
            '"org.hackerelite.base:desktop.bank.menu."', '"org.example.bank:"'
        ),
        "action-error": menu.replace(
            "host.request(action)", 'host.request(action); error("discard action")'
        ),
        "silent": menu.replace("host.request(action)", "local ignored=action"),
        "dial-error": nav.replace(
            "host.dial_account()", 'host.dial_account(); error("discard dial")'
        ),
        "connect-error": nav.replace(
            'host.connect_account("menu")',
            'host.connect_account("menu"); error("discard connection")',
        ),
        "wrong-mode": nav.replace(
            'host.connect_account("menu")', 'host.connect_link("about")'
        ),
        "suppress": nav.replace("host.dial_account()", "local ignored=true"),
        "feature": nav,
        "requires": nav,
    }
    originals = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, source in sources.items():
        is_nav = name in {
            "dial-error",
            "connect-error",
            "wrong-mode",
            "suppress",
            "feature",
            "requires",
        }
        target = "desktop.navigation" if is_nav else "desktop.bank-menu"
        folder = root / ("bank-" + name)
        m = gameplay_pack(folder)
        m["id"] = "org.example.bank"
        m["dependencies"] = {"org.hackerelite.base": "0.74.0"}
        if is_nav:
            m["requires"] += [
                "desktop-navigation-v1",
                "desktop-map-v1",
                "desktop-connection-v1",
                "desktop-local-v1",
                "desktop-quick-link-v1",
                "desktop-bank-pages-v1",
            ]
            if name == "feature":
                m["requires"].remove("desktop-bank-pages-v1")
            if name != "feature":
                m["requires"].append("desktop-account-v1")
            if name == "requires":
                m["requires"].remove("desktop-connection-v1")
                m["requires"].remove("desktop-quick-link-v1")
        else:
            m["requires"] += ["desktop-bank-menu-v1", "messageformat-v1"]
        declaration = copy.deepcopy(manifest["behaviors"][target])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": declaration}
        m["replacements"] = {"org.hackerelite.base:" + target: "flow"}
        values = {"title": message("Notice"), "body": message("Custom bank")}
        if name == "custom":
            values = {
                k.removeprefix("desktop.bank.menu."): copy.deepcopy(v)
                for k, v in originals.items()
                if k.startswith("desktop.bank.menu.")
            }
            values["title"]["text"] = "Vault: {bank}"
            values["account.label"]["text"] = "My account"
        write_json(folder / "manifest.json", m)
        write_json(
            folder / "locales/en.json",
            {"format_version": 1, "locale": "en", "messages": values},
        )
        (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")


if __name__ == "__main__":
    contract, data, base = (str(Path(x).resolve()) for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite bank ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [
                contract,
                directory,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"),
            ],
            cwd=directory,
            capture_output=True,
            encoding="utf-8",
            timeout=280,
            check=False,
        )
        assert "bank-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
