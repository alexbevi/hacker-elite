# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected computer identities independently of display catalogs."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    manifest = json.loads((base / "manifest.json").read_text())
    key = "session.host.bank"
    translated, _ = translation_fixture(
        root / "translation",
        namespace="org.hackerelite.base",
        locale="en",
        messages={key: message("Translated bank label")},
        replaces=[key],
    )
    translated["dependencies"]["org.hackerelite.base"] = manifest["version"]
    write_json(root / "translation/manifest.json", translated)
    bodies = {
        "custom": 'calls = calls + 1; if calls ~= 1 then error("reused query VM") end; '
        'if name ~= "org.hackerelite.base:session.host.bank" and name ~= "org.example.flow:sample.text" '
        'then error("wrong selector") end; '
        'return "Banque privée"',
        "unknown": 'return ""',
        "limit": 'return string.rep("x", 63)',
        "utf8-limit": 'return string.rep("€", 21)',
        "error": 'error("computer lookup stopped")',
        "host": "return host.random(0, 1)",
        "load-host": 'return "unreachable"',
        "type": "return true",
        "oversize": 'return string.rep("x", 64)',
        "utf8-oversize": 'return string.rep("€", 22)',
        "nul": 'return "bad\\0name"',
        "utf8": "return string.char(255)",
        "budget": "while true do end",
        "signature": 'return ""',
        "missing": 'return ""',
        "retired": 'return ""',
    }
    for name, body in bodies.items():
        directory = root / name
        pack = gameplay_pack(directory)
        pack["requires"].append("session-initialize-v6")
        pack["dependencies"] = {"org.hackerelite.base": manifest["version"]}
        declaration = copy.deepcopy(manifest["behaviors"]["session.initialize"])
        declaration["script"] = "scripts/flow.lua"
        if name == "signature":
            declaration["exports"]["computer_name"]["arguments"] = ["integer"]
        if name == "missing":
            del declaration["exports"]["computer_name"]
        if name == "retired":
            pack["requires"].remove("session-initialize-v6")
            pack["requires"].append("session-initialize-v4")
        pack["behaviors"] = {"initialize": declaration}
        pack["replacements"] = {"org.hackerelite.base:session.initialize": "initialize"}
        write_json(directory / "manifest.json", pack)
        source = (
            'local function forbidden() error("must not initialize or deliver") end\n'
            "local calls = 0\n"
            "return {initialize=forbidden, deliver=forbidden, initialize_files=forbidden,\n"
            'message_sender=function() return "" end,\n'
            "computer_name=function(name) " + body + " end}\n"
        )
        if name == "load-host":
            source = "host.random(0, 1)\n" + source
        (directory / "scripts/flow.lua").write_text(source, encoding="utf-8")


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(
        prefix="hacker élite computer names "
    ) as directory:
        root = Path(directory)
        fixtures(root, base)
        subprocess.run(
            [str(binary), str(data), str(base), str(root)], check=True, timeout=90
        )
