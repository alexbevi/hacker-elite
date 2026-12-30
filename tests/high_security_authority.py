# SPDX-License-Identifier: GPL-3.0-or-later
"""Criminal account/cypher authority, scoped proof and saved continuation."""
import copy
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from gateway_fixture import write_gateway_catalog
from security_reset import WORDS, computer, reference


def fixtures(root, base):
    dataset = root / "dataset"
    dataset.mkdir()
    write_gateway_catalog(dataset)
    for name in ["data", "graphics", "loading", "sounds", "music", "fonts"]:
        (dataset / (name + ".dat")).write_bytes(archive([("data/wordlist.txt", WORDS)] if name == "data" else []))
    model = json.loads((base / "manifest.json").read_text())
    original = behavior_script(base, "world.authentication").read_text()
    normal = 'if host.cypher_known() and unlocked == 0 then host.grant("Admin", 1)'
    sources = {
        "custom": original.replace(normal, 'if host.criminal_known() and host.computer_role()=="criminal" and host.cypher_difficulty()==37 and unlocked==17 then host.grant("Lua Cypher é",4)')
                          .replace("host.account_security(i)", "7"),
        "late-error": original.replace(normal, 'if unlocked==0 then host.grant("Private",1);error("high-authority-private-marker")'),
        "cypher-missing": original.replace(normal, 'if false then host.grant("Admin",1)').replace("else host.deny() end\n        return nil\n    end,\n    password", "end\n        return nil\n    end,\n    password"),
        "cypher-double": original.replace('then host.grant("Admin", 1)', 'then host.grant("Admin",1);host.deny()'),
        "cypher-host": original.replace(normal, 'if host.account_count()==0 then host.grant("Admin",1)'),
        "cypher-budget": original.replace(normal, 'if (function() while true do end end)() then host.grant("Admin",1)'),
        "cypher-module": "host.cypher_known()\n" + original,
        "module-private": 'error("high-authority-private-marker")',
        "cypher-signature": original,
    }
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["requires"].append("world-authentication-v10")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["world.authentication"])
        declaration["script"] = "scripts/flow.lua"
        if name == "cypher-signature":
            declaration["exports"]["cypher"]["arguments"] = ["boolean"]
        manifest["behaviors"] = {"authentication": declaration}
        manifest["replacements"] = {"hacker-elite:world.authentication": "authentication"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)
    folder = root / "broken-initializer"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("high-security-v3")
    manifest["dependencies"] = {"hacker-elite": model["version"]}
    declaration = copy.deepcopy(model["behaviors"]["world.high-security"])
    declaration["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"high": declaration}
    manifest["replacements"] = {"hacker-elite:world.high-security": "high"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text('error("high-authority-private-marker")')
    folder = root / "limit-initializer"
    gameplay_pack(folder)
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text("return {satisfied=function(k,s)return s~=10 end,initialize=function(k)while true do end end,review=function(c,s,m)return nil end,finish=function()host.deny();return nil end}")
    high = behavior_script(base, "world.high-security").read_text()
    high_sources = {
        "high-denied": 'return {initialize=function(k)return nil end,review=function(c,s,m)return nil end,finish=function()host.level(0,7);host.deny();return nil end}',
        "high-review-error": high.replace('review = function(returned_kind, security, monitor_running)', 'review = function(returned_kind, security, monitor_running) host.level(0,3);error("high-authority-private-marker")'),
        "high-finish-error": high.replace('finish = function()', 'finish = function() host.level(0,3);host.grant("Private",1);error("high-authority-private-marker")'),
        "high-reselected": 'return {satisfied=function(k,s)return k=="password" and s==10 end,initialize=function(k)error("high-authority-private-marker") end,review=function(c,s,m)return nil end,finish=function()host.level(0,2);host.grant("Changed é",5);return nil end}',
        "high-two-traces": '''
return {
  initialize = function() return nil end,
  review = function(child, security, monitor)
    assert(monitor and host.system_count() == 2)
    assert(host.system_type(1) == 4 and host.system_enabled(1) and not host.system_bypassed(1))
    if child == "cypher" then host.level(1, security) end
    host.trace(0)
    host.trace(1)
    return nil
  end,
  finish = function() host.deny(); return nil end,
}
''',
    }
    for name, source in high_sources.items():
        folder = root / name
        gameplay_pack(folder)
        pack = copy.deepcopy(manifest)
        if name == "high-two-traces":
            pack["requires"].append("high-security-review-systems-v1")
        write_json(folder / "manifest.json", pack)
        if "satisfied" not in source:
            source=source.replace('return {','return {satisfied=function(k,s)return s~=10 end,',1)
        (folder / "scripts/flow.lua").write_text(source)
    folder = root / "trace-draws"
    trace_manifest = gameplay_pack(folder)
    trace_manifest["id"] = "org.example.trace"
    trace_manifest["requires"].append("world-security-v10")
    trace_manifest["dependencies"] = {"hacker-elite": model["version"]}
    trace_declaration = copy.deepcopy(model["behaviors"]["world.security"])
    trace_declaration["script"] = "scripts/flow.lua"
    trace_manifest["behaviors"] = {"security": trace_declaration}
    trace_manifest["replacements"] = {"hacker-elite:world.security": "security"}
    write_json(folder / "manifest.json", trace_manifest)
    (folder / "scripts/flow.lua").write_text(behavior_script(base, "world.security").read_text().replace(
        'elseif event == "trace-request" then begin_trace()',
        'elseif event == "trace-request" then begin_trace(); deadline=deadline+host.random31()%17').replace(
        'elseif event == "systems-changed" then',
        'elseif event == "systems-changed" then error("Unexpected fake security event")'))
    folder = root / "return-order"
    gameplay_pack(folder)
    order_manifest = copy.deepcopy(trace_manifest)
    order_manifest["id"] = "org.example.return"
    write_json(folder / "manifest.json", order_manifest)
    (folder / "scripts/flow.lua").write_text(behavior_script(base, "world.security").read_text().replace(
        'elseif event == "trace-request" then begin_trace()',
        'elseif event == "trace-request" then begin_trace();deadline=(deadline*3+host.random31()%17+31)%4294967296').replace(
        'elseif event == "login" then',
        'elseif event == "login" then deadline=(deadline*3+host.random31()%17+17)%4294967296'))
    expected = reference([computer(type=0, address="10.20.30.41", role="criminal",
        systems=[[1, 1, False, False], [4, 1, True, False]],
        accounts=[[1, "admin"], [2, "readwrite"], [3, "readonly"]])], 12345)
    write_json(root / "reset.json", expected)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite high authority ") as directory:
        root = Path(directory)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        for mode in ["prepare", "restart"]:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                      for folder in root.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
            result = subprocess.run([*command, mode], text=True, capture_output=True, timeout=100)
            print(result.stdout, end="")
            assert "high-authority-private-marker" not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            if mode == "restart":
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                                  for folder in root.glob("*-saved") for p in folder.rglob("*") if p.is_file()}
