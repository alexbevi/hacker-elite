# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the live finance pane, native polling and selected-provider failures."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    connection_fixtures(root, base)
    manifest = json.loads((base / "manifest.json").read_text())
    original = (base / "scripts/desktop_finance.lua").read_text()
    marker = "        previous, last_poll = balance, seconds"
    cases = {
        "start-after": original.replace(
            "        return nil", '        error("discard pane")', 1
        ),
        "start-wrong": original.replace("        return nil", "        return true", 1),
        "start-silent": "return {start=function() return nil end,advance=function(now) return nil end,activate=function(action) return nil end}",
        "start-budget": original.replace(
            "        return nil", "        while true do end", 1
        ),
        "start-scope": "local x=host.balance()\n" + original,
        "missing": original.replace(
            'prefix .. "title"', '"org.example.finance:missing"'
        ),
        "advance-after": original.replace(marker, '        error("discard row")'),
        "advance-wrong": original.replace(
            marker + "\n        return nil", marker + "\n        return true"
        ),
        "advance-budget": original.replace(marker, "        while true do end"),
        "advance-duplicate": original.replace(
            marker,
            '        host.update(prefix.."total",prefix.."account.number",prefix.."account.bank",prefix.."account.balance","",0)\n'
            + marker,
        ),
        "silent": original[: original.index("    advance =")]
        + "    advance=function(now) return nil end,activate=function(action) return nil end}",
        "action-error": original.replace(
            "host.request(action)", 'host.request(action); error("discard action")'
        ),
        "page-message": original.replace(
            "host.request(action)",
            'host.show_message("org.example.finance:title","org.example.finance:body")',
        ),
        "custom": original.replace(
            '"org.hackerelite.base:desktop.finance."', '"org.example.finance:"'
        ),
        "feature": original,
        "requires": original,
    }
    base_messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, source in cases.items():
        directory = root / ("finance-" + name)
        m = gameplay_pack(directory)
        m["id"] = "org.example.finance"
        m["dependencies"] = {"org.hackerelite.base": "0.48.0"}
        m["requires"].append("messageformat-v1")
        if name != "feature":
            m["requires"].append("desktop-finance-v1")
        if name == "requires":
            m["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.finance"])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": declaration}
        m["replacements"] = {"org.hackerelite.base:desktop.finance": "flow"}
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        messages = {"title": message("Notice"), "body": message("Read-only account")}
        if name == "custom":
            messages.update(
                {
                    k.removeprefix("desktop.finance."): copy.deepcopy(v)
                    for k, v in base_messages.items()
                    if k.startswith("desktop.finance.")
                }
            )
            messages["title"]["text"] = "VAULT"
            messages["total"]["text"] = (
                "Available {balance,number,::precision-integer group-off}"
            )
        write_json(directory / "manifest.json", m)
        write_json(
            directory / "locales/en.json",
            {"format_version": 1, "locale": "en", "messages": messages},
        )
    nav = (base / "scripts/desktop_navigation.lua").read_text()
    for name in (
        "local-silent",
        "local-after",
        "local-feature",
        "local-requires",
        "close-after",
    ):
        directory = root / ("finance-" + name)
        m = gameplay_pack(directory)
        m["id"] = "org.example.finance"
        m["dependencies"] = {"org.hackerelite.base": "0.48.0"}
        m["requires"] += ["desktop-navigation-v1", "desktop-map-v1"]
        if name != "local-feature":
            m["requires"].append("desktop-local-v1")
        if name == "local-requires":
            m["requires"].remove("desktop-navigation-v1")
            m["requires"].remove("desktop-map-v1")
        declaration = copy.deepcopy(manifest["behaviors"]["desktop.navigation"])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": declaration}
        m["replacements"] = {"org.hackerelite.base:desktop.navigation": "flow"}
        source = nav.replace(
            "host.set_local(action)",
            "if false then host.set_local(action) end"
            if name == "local-silent"
            else 'host.set_local(action); error("discard local")'
            if name == "local-after"
            else "host.set_local(action)",
        )
        if name == "close-after":
            source = source.replace(
                'host.set_local("none")',
                'host.set_local("none"); host.play_sound("sounds/close.wav", 0.25); error("discard close")',
            )
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")
        write_json(directory / "manifest.json", m)


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite finance ") as directory:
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
        assert "finance-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
