# SPDX-License-Identifier: GPL-3.0-or-later
"""Check prepared world publication using authored queues and installed rules."""

import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from world_mail import fixtures


def sender_fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"][
        "session.initialize"
    ]
    for name, body in {
        "custom": 'return "practice@example"',
        "unknown": 'return ""',
        "error": 'error("sender query stopped")',
        "host": "return host.random(0, 1)",
        "oversize": 'return "' + "x" * 128 + '"',
        "nul": 'return "bad\\0sender"',
        "type": "return true",
        "late": 'if id == 1 then return "first@example" end; error("later sender stopped")',
    }.items():
        directory = root / ("sender-" + name)
        pack = gameplay_pack(directory)
        pack["id"] = "org.example.sender"
        pack["requires"].append("session-initialize-v4")
        pack["dependencies"] = {"org.hackerelite.base": "0.116.0"}
        pack["behaviors"] = {"initialize": copy.deepcopy(declaration)}
        pack["behaviors"]["initialize"]["script"] = "scripts/sender.lua"
        pack["replacements"] = {"org.hackerelite.base:session.initialize": "initialize"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/sender.lua").write_text(
            'local function forbidden() error("must not regenerate world or files") end\n'
            "return {initialize=forbidden, deliver=forbidden, initialize_files=forbidden,\n"
            "message_sender=function(id, from, subject) " + body + " end}\n"
        )


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (
        Path(sys.argv[sys.argv.index("--example") + 1]).resolve()
        if "--example" in sys.argv
        else Path(__file__).resolve().parent.parent / "examples/packs/org.example.mail"
    )
    with tempfile.TemporaryDirectory(prefix="hacker élite world mail ") as directory:
        root = Path(directory)
        fixtures(root, base)
        sender_fixtures(root, base)
        result = subprocess.run(
            [str(binary), str(data), str(base), str(root), str(example)],
            capture_output=True,
            text=True,
            timeout=150,
            check=False,
        )
        assert "mail-private-marker" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
