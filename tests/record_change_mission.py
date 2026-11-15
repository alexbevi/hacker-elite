# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected record-change predicates, scoped bank observations and failure paths."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    sources = {
        "custom": 'return {evaluate=function() return "completed" end}',
        "reject": 'return {evaluate=function() return "rejected" end}',
        "fresh": 'local n=0;return {evaluate=function() n=n+1;if n~=1 then error("retained") end;return "completed" end}',
        "observations": '''return {evaluate=function(to,body,contact,description,record,field,a,b)
            assert(to==contact and description=="Captured claim" and field=="University")
            assert(host.computer_known() and host.record_exists("Alias. Person"))
            assert(host.field_present("Alias. Person") and not host.field_present("Missing"))
            assert(host.field_value("Alias. Person")=="Physics, Class 1")
            assert(host.contains(body,description) and host.contains("", ""))
            return "completed" end}''',
        "failure": 'return {evaluate=function() error("record-claim-private-marker") end}',
        "module": 'error("record-claim-private-marker")',
        "module-host": 'host.computer_known();return {evaluate=function() return "completed" end}',
        "invalid": 'return {evaluate=function() return "invented" end}',
        "type": 'return {evaluate=function() return true end}',
        "budget": 'return {evaluate=function() while true do end end}',
        "heap": 'return {evaluate=function() local s=string.rep("x",2097152);return "completed" end}',
        "host-budget": 'return {evaluate=function() for i=1,100 do host.computer_known() end;return "completed" end}',
        "missing-record": 'return {evaluate=function() host.field_value("Missing");return "completed" end}',
        "field-arity": 'return {evaluate=function() host.field_value("Alias. Person","Other");return "completed" end}',
        "other-computer": 'return {evaluate=function() host.computer_known("Other");return "completed" end}',
        "mutation": 'return {evaluate=function() host.field("Other","Changed");return "completed" end}',
        "long-query": 'return {evaluate=function() host.record_exists(string.rep("x",64));return "completed" end}',
        "nul-query": 'return {evaluate=function() host.record_exists("A"..string.char(0));return "completed" end}',
        "utf8-query": 'return {evaluate=function() host.record_exists(string.char(255));return "completed" end}',
        "missing-field": 'return {evaluate=function() host.field_value("Missing Field");return "completed" end}',
        "no-bank": 'return {evaluate=function() host.field_value("Alias. Person");return "completed" end}',
    }
    for name in ["feature", "schema", "signature", "extra-export", "no-gameplay"]:
        sources[name] = sources["custom"]
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        if name != "feature":
            manifest["requires"].append("record-change-mission-v1")
        if name == "no-gameplay":
            manifest["requires"].remove("behaviors-v1")
        declaration = copy.deepcopy(model["behaviors"]["missions.record-change"])
        declaration["script"] = "scripts/flow.lua"
        if name == "schema": declaration["state_schema"] = 1
        if name == "signature": declaration["exports"]["evaluate"]["arguments"] = ["string"]
        if name == "extra-export": declaration["exports"]["extra"] = copy.deepcopy(declaration["exports"]["evaluate"])
        manifest["behaviors"] = {"query": declaration}
        manifest["replacements"] = {"org.hackerelite.base:missions.record-change": "query"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite record claims ") as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True,
                                text=True, timeout=90)
        print(result.stdout, end="")
        assert "record-claim-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
