# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent high-security state tables and selected-provider failures."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path

from gameplay_pack_fixture import behavior_script
from behavior_fixture import gameplay_pack
from catalog_fixture import write_json


def vectors():
    states = [[], [{"kind": "password", "security": 0}], [{"kind": "cypher", "security": 10}]]
    for a, b in [(10, 10), (1, 10), (10, 4), (1, 4), (4, 1), (0, 0), (9, 9), (11, 1), (2147483647, 0)]:
        state = [{"kind": "password", "security": a}, {"kind": "cypher", "security": b}]
        states.extend([state, state[::-1]])
    states.append([{"kind": "voice", "security": 1}])
    for a, b, c in [(10, 10, 10), (1, 10, 1), (1, 1, 10), (10, 1, 1),
                    (4, 1, 3), (0, 0, 0), (11, 1, 1), (2147483647, 0, 0)]:
        state = [dict(kind=kind, security=level) for kind, level in zip(["password", "voice", "cypher"], [a, b, c])]
        states.extend([state, state[::-1]])
    rows = []
    for state in states:
        security = max([1] + [c["security"] for c in state])
        rows.append({"operation": "finish", "before": state,
                     "after": [dict(c, security=10) for c in state] if security < 10 else state,
                     "grant": security if security < 10 else None})
        for child in ["", "password", "voice", "cypher"]:
            for level in [0, 4, 10, 2147483647]:
                for monitor in [False, True]:
                    after = [dict(c, security=level) if c["kind"] == child and level < 10 else dict(c) for c in state]
                    rows.append({"operation": "review", "before": state, "after": after, "child": child,
                                 "security": level, "monitor": monitor,
                                 "traces": sum(c["security"] != 10 for c in after) if monitor else 0})
    return rows


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    original = behavior_script(base, "world.high-security").read_text()
    custom = """return {
initialize=function(family,known) host.require("cypher",27);host.require("password",3);return nil end,
review=function(child,security,monitor)
  assert(not monitor and host.system_count() == 0)
  for i=0,host.count()-1 do
    if host.kind(i)==child then host.level(i,security+2) end
    host.trace(i)
  end;return nil end,
finish=function()
  host.grant("Lua Verified é",7)
  for i=0,host.count()-1 do host.level(i,0) end
  return nil end,
satisfied=function(k,s)return k=='cypher' and s>=20 or k=='password' and s==10 end}"""
    sources = {
        "custom": custom,
        "empty": "return {initialize=function(k)return nil end,review=function(c,s,m)return nil end,finish=function()host.grant('Empty',0);return nil end}",
        "password-only": "return {initialize=function(f,k)host.require('password',10);return nil end,review=function(c,s,m)return nil end,finish=function()host.deny();return nil end}",
        "bank-custom": custom.replace('host.require("cypher",27);host.require("password",3);',
            'if family~="bank" then error("Expected bank") end;if not known then host.cypher(77) end;'
            'host.require("voice",27);host.require("cypher",4);host.require("password",3);'),
        "bank-late-error": original.replace('if family == "bank" then',
            'if not cypher_known then host.cypher(77);error("high-security-private-marker") end\n        if family == "bank" then'),
        "fresh": """local calls=0;return {
initialize=function(k) calls=calls+1;host.require("password",calls);return nil end,
review=function(c,s,m) calls=calls+1;if c=="password" then host.level(0,calls) end;return nil end,
finish=function() calls=calls+1;host.grant("Fresh",calls);return nil end}""",
        "module-host": "host.require('password',10)\n" + original,
        "module-read": "host.count()\n" + original,
    }
    def replace(operation, body):
        exports = {"initialize": "function(k)", "review": "function(c,s,m)", "finish": "function()", "satisfied": "function(k,s)"}
        return "return {" + ",".join(name + "=" + args + (body if name == operation else "return false" if name=='satisfied' else "return nil") + " end"
                                    for name, args in exports.items()) + "}"
    invalid = {
        "unknown-kind": ("initialize", "host.require('other',10);return nil"),
        "duplicate-kind": ("initialize", "host.require('password',10);host.require('password',1);return nil"),
        "negative-level": ("initialize", "host.require('password',-1);return nil"),
        "overflow-level": ("initialize", "host.require('password',2147483648);return nil"),
        "float-level": ("initialize", "host.require('password',1.5);return nil"),
        "wrong-phase": ("initialize", "host.grant('Invalid',1);return nil"),
        "missing-cypher": ("initialize", "host.require('cypher',10);return nil"),
        "overwrite-cypher": ("initialize", "host.cypher(77);return nil"),
        "duplicate-cypher": ("initialize", "host.cypher(77);host.cypher(1);return nil"),
        "negative-cypher": ("initialize", "host.cypher(-1);return nil"),
        "overflow-cypher": ("initialize", "host.cypher(2147483648);return nil"),
        "review-cypher": ("review", "host.cypher(1);return nil"),
        "wrong-child": ("review", "host.level(1,1);return nil"),
        "duplicate-write": ("review", "host.level(0,1);host.level(0,2);return nil"),
        "negative-index": ("review", "host.security(-1);return nil"),
        "range-index": ("review", "host.kind(2);return nil"),
        "duplicate-trace": ("review", "host.trace(0);host.trace(0);return nil"),
        "review-grant": ("review", "host.grant('Invalid',1);return nil"),
        "finish-trace": ("finish", "host.trace(0);host.grant('Invalid',1);return nil"),
        "missing-outcome": ("finish", "return nil"),
        "double-outcome": ("finish", "host.grant('Invalid',1);host.deny();return nil"),
        "empty-name": ("finish", "host.grant('',1);return nil"),
        "long-name": ("finish", "host.grant(string.rep('x',128),1);return nil"),
        "nul-name": ("finish", "host.grant('bad'..string.char(0),1);return nil"),
        "invalid-utf8": ("finish", "host.grant(string.char(255),1);return nil"),
        "late-error": ("finish", "host.grant('Private',1);host.level(0,1);error('high-security-private-marker')"),
        "no-random": ("initialize", "host.random(1,2);return nil"),
        "instructions": ("initialize", "while true do end"),
        "heap": ("initialize", "local s=string.rep('x',1048576);return nil"),
        "host-budget": ("review", "for i=1,1000 do host.security(0) end;return nil"),
        "wrong-return": ("initialize", "return true"),
        "satisfaction-host": ("satisfied", "host.count();return true"),
        "satisfaction-write": ("satisfied", "host.level(0,1);return true"),
        "satisfaction-grant": ("satisfied", "host.grant('Invalid',1);return true"),
        "satisfaction-require": ("satisfied", "host.require('password',10);return true"),
        "satisfaction-trace": ("satisfied", "host.trace(0);return true"),
        "satisfaction-error": ("satisfied", "error('high-security-private-marker')"),
        "satisfaction-return": ("satisfied", "return 1"),
        "satisfaction-instructions": ("satisfied", "while true do end"),
    }
    for name, (operation, body) in invalid.items():
        sources[name] = replace(operation, body)
    for name in ["feature", "legacy-feature", "schema", "initialize-signature", "review-signature", "finish-signature", "satisfied-signature", "satisfied-result", "extra-export", "no-gameplay"]:
        sources[name] = original
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != "feature":
            manifest["requires"].append("high-security-v2" if name=='legacy-feature' else "high-security-v3")
        if name == "custom":
            manifest["requires"].append("high-security-review-systems-v1")
        if name == "no-gameplay":
            manifest["requires"].remove("behaviors-v1")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["world.high-security"])
        declaration["script"] = "scripts/flow.lua"
        if name == "schema":
            declaration["state_schema"] = 1
        if name.endswith("-signature"):
            declaration["exports"][name.removesuffix("-signature")]["arguments"].append("integer")
        if name == "satisfied-result":
            declaration["exports"]["satisfied"]["result"] = "integer"
        if name == "extra-export":
            declaration["exports"]["extra"] = declaration["exports"]["finish"]
        if name == "host-budget":
            declaration["limits"]["host_calls"] = 8
        manifest["behaviors"] = {"high-security": declaration}
        manifest["replacements"] = {"hacker-elite:world.high-security": "high-security"}
        write_json(folder / "manifest.json", manifest)
        if name == "fresh":
            source=source.replace('return {','return {satisfied=function(k,s)calls=calls+1;return calls==1 end,',1)
        elif "satisfied" not in source:
            source=source.replace('return {','return {satisfied=function(k,s)return s~=10 end,',1)
        (folder / "scripts/flow.lua").write_text(source)
    write_json(root / "failures.json", {name: operation for name, (operation, _) in invalid.items()})


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite high security ") as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / "vectors.json", vectors())
        result = subprocess.run([str(binary), str(data), str(base), str(root)],
                                text=True, capture_output=True, timeout=80)
        print(result.stdout, end="")
        assert "high-security-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
