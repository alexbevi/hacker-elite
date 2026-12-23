# SPDX-License-Identifier: GPL-3.0-or-later
"""Check selected remote-bank definitions and transactional legacy upgrades."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    source = behavior_script(base, "session.initialize").read_text()
    manifest = json.loads((base / "manifest.json").read_text())
    first, last = source.index("  initialize_files = function()"), source.index("  message_sender = function(")
    bodies = {
        "custom": source[first:last].replace("test, 20", "test, 12").replace('"Random file", 1, 3, 4, 1, 1.0', '"Random file", 1, 3, 7, 1, 2.5'),
        "empty": '  initialize_files = function() host.remote_bank(test, 0); return nil end,\n',
        "none": '  initialize_files = function() return nil end,\n',
        "error": '  initialize_files = function() host.remote_bank(test,20); host.remote_file(test,"Partial",1,1,0,0,1.0,0,-1); error("file phase failure") end,\n',
        "existing": '  initialize_files = function() host.remote_bank(test,20); host.remote_file(test,"Overwrite",1,1,0,0,1.0,0,-1) end,\n',
        "unknown": '  initialize_files = function() host.remote_bank("unknown",20) end,\n',
        "gateway": '  initialize_files = function() host.remote_bank("127.0.0.1",20) end,\n',
        "capacity": '  initialize_files = function() host.remote_bank(test,65537) end,\n',
        "overlap": '  initialize_files = function() host.remote_bank(test,20); host.remote_file(test,"A",1,2,0,0,1.0,0,0); host.remote_file(test,"B",1,1,0,0,1.0,0,0) end,\n',
        "rng": '  initialize_files = function() host.random(0,10) end,\n',
        "world": source[first:last],
    }
    for name, body in bodies.items():
        if "return nil" not in body:
            body = body.removesuffix("end,\n") + "return nil end,\n"
        directory = root / name
        pack = gameplay_pack(directory)
        pack["requires"].append("session-initialize-v6")
        pack["dependencies"] = {"org.hackerelite.base": manifest["version"]}
        pack["behaviors"] = {"initialize": copy.deepcopy(manifest["behaviors"]["session.initialize"])}
        pack["behaviors"]["initialize"]["script"] = "scripts/flow.lua"
        pack["replacements"] = {"org.hackerelite.base:session.initialize": "initialize"}
        text = source[:first] + body + source[last:]
        if name == "world":
            text = text.replace("initialize = function()", 'initialize = function() error("must not initialize world")')
            text = text.replace("deliver = function()", 'deliver = function() error("must not redeliver")')
        (directory / "scripts/flow.lua").write_text(text)
        write_json(directory / "manifest.json", pack)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite remote banks ") as folder:
        root = Path(folder)
        fixtures(root, base)
        subprocess.run([str(binary), str(root), str(data), str(base)], check=True, timeout=120)
