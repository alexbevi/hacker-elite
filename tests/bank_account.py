# SPDX-License-Identifier: GPL-3.0-or-later
"""Read-only account-page timing, replacement and cancellation contracts."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from bank import fixtures as bank_fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    bank_fixtures(root, base)
    manifest = json.loads((base / "manifest.json").read_text())
    source = (base / "scripts/bank_account.lua").read_text()
    variants = {
        "custom": source.replace(
            "org.hackerelite.base:desktop.bank.account.", "org.example.account:"
        ).replace("loan <= 3000 and 20", "loan <= 3000 and 17"),
        "start-error": source.replace(
            "        return nil", '        error("discard account")', 1
        ),
        "first-error": source.replace(
            "        last_poll = seconds", '        error("discard first poll")'
        ),
        "advance-error": source.replace(
            "        last_poll = seconds",
            '        if last_poll then error("discard later poll") end; last_poll = seconds',
        ),
        "silent": source.replace('host.request("menu")', "local ignored = action"),
        "action-error": source.replace(
            'host.request("menu")', 'host.request("menu"); error("discard close")'
        ),
        "duplicate": source.replace("host.field(field,", 'host.field("owner",'),
        "feature": source,
        "requires": source,
    }
    original = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, script in variants.items():
        folder = root / ("account-" + name)
        m = gameplay_pack(folder)
        m["id"] = "org.example.account"
        m["dependencies"] = {"org.hackerelite.base": "0.93.0"}
        target = "desktop.bank-account"
        m["requires"] += ["messageformat-v1"]
        if name != "feature":
            m["requires"].append("desktop-bank-account-v1")
        if name == "requires":
            m["requires"].remove("messageformat-v1")
        declaration = copy.deepcopy(manifest["behaviors"][target])
        declaration["script"] = "scripts/flow.lua"
        m["behaviors"] = {"flow": declaration}
        m["replacements"] = {"org.hackerelite.base:" + target: "flow"}
        values = {
            k.removeprefix("desktop.bank.account."): copy.deepcopy(v)
            for k, v in original.items()
            if k.startswith("desktop.bank.account.")
        }
        values["subtitle"]["text"] = "Custom account"
        values["apr"]["text"] = "{rate,number,::precision-integer group-off}%"
        write_json(folder / "manifest.json", m)
        write_json(
            folder / "locales/en.json",
            {"format_version": 1, "locale": "en", "messages": values},
        )
        (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")


if __name__ == "__main__":
    contract, data, base = (str(Path(x).resolve()) for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite account ") as directory:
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
