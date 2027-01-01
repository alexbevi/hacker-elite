# SPDX-License-Identifier: GPL-3.0-or-later
"""Initialized facts, independent native password vectors and replacement isolation."""
import copy
import json
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from security_reset import WORDS, computer, reference


def service_recovery_packs(root, model):
    market = "host.recover_stock_market()"
    notices = "host.recover_fixed_notices()"
    studios = "host.recover_introversion(); host.recover_protovision()"
    named_studios = 'host.recover_introversion("world.introversion"); host.recover_protovision()'
    for name, calls, named in (
        ("service-stock-first", "", False),
        ("service-notices-first", f"{notices}; {market}; {studios}", False),
        ("service-incomplete", f"{market}; {notices}", False),
        ("service-duplicate", f"{market}; {market}; {notices}; {studios}", False),
        ("service-named", f'host.recover_stock_market("org.example.flow:market"); {notices}; {named_studios}', True),
        ("service-named-foreign", f'host.recover_stock_market("foreign:market"); {notices}; {named_studios}', True),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["dependencies"] = {"hacker-elite": model["version"]}
        market_rule = "world.stock-market"
        pack["behaviors"] = {
            "market": dict(model["behaviors"][market_rule], script="scripts/market.lua"),
        }
        pack["replacements"] = {} if named else {f"hacker-elite:{market_rule}": "market"}
        (folder / "scripts/market.lua").write_text("""
local function recover_market()
    local address = "265.125.767.1"
    return host.existing_site(address, "OCP remote monitoring system", "OCP") and address or ""
end
return {recover_market = recover_market}
""", encoding="utf-8")
        if calls:
            flow = "session.restore-service-roles"
            pack["requires"].append("restore-service-roles-v1")
            if named:
                pack["requires"].append("restore-service-role-rules-v1")
            pack["behaviors"]["flow"] = dict(model["behaviors"][flow], script="scripts/flow.lua")
            pack["replacements"][f"hacker-elite:{flow}"] = "flow"
            (folder / "scripts/flow.lua").write_text(
                f"return {{run = function() {calls}; return nil end}}\n", encoding="utf-8")
        write_json(folder / "manifest.json", pack)


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    folder = root / 'opening-policy'
    manifest = gameplay_pack(folder)
    manifest['id'] = 'org.example.initialized-opening'
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].extend(['company-administrators-v2', 'company-admin-replacement-v1', 'mission-generation-v15'])
    manifest['behaviors'], manifest['replacements'] = {}, {}
    # The initialized-computer fixture supplies credentials without an ordinary mission world.
    generation = behavior_script(base, 'missions.generate').read_text()
    opening = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert generation.count(opening) == 1
    for name, target, source in [
        ('administrators', 'world.company-administrators', """return {initialize=function()
for i=0,host.company_count()-1 do
 if not host.administrator_known(i) then
  if not host.managing_director_known(i) then host.capture_managing_director(i,'Unlisted') end
  host.capture_administrator(i,'Unlisted')
 end
end
return nil end}"""),
        ('repair', 'world.company-admin-replacement', 'return {replace=function()return nil end,repair=function()return nil end}'),
        ('generation', 'missions.generate', generation.replace(opening, 'initialize=function() return nil end')),
    ]:
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/' + name + '.lua'
        manifest['behaviors'][name] = declaration
        manifest['replacements']['hacker-elite:' + target] = name
        (folder / declaration['script']).write_text(source)
    write_json(folder / 'manifest.json', manifest)
    for name, calls in (
        ("notice-priority", 'host.recover_notice("sjgames-notice"); host.recover_notice("ocp-notice")'),
        ("notice-duplicate", 'host.recover_notice("sjgames-notice"); host.recover_notice("sjgames-notice")'),
        ("notice-foreign", 'host.recover_notice("uplink-test")'),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack["dependencies"] = {"hacker-elite": model["version"]}
        pack["requires"].append("fixed-notice-recovery-v1")
        pack["behaviors"] = {
            "flow": dict(model["behaviors"]["world.fixed-notice-recovery"], script="scripts/flow.lua"),
            "query": dict(model["behaviors"]["world.fixed-notices"], script="scripts/query.lua"),
        }
        pack["replacements"] = {
            "hacker-elite:world.fixed-notice-recovery": "flow",
            "hacker-elite:world.fixed-notices": "query",
        }
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/flow.lua").write_text(
            f"return {{run = function() {calls}; return nil end}}\n", encoding="utf-8")
        (folder / "scripts/query.lua").write_text("""
local function recover_notice(role)
    local address = "265.125.767.1"
    assert(role == "ocp-notice" or role == "sjgames-notice")
    return host.existing_site(address, "OCP remote monitoring system", "OCP") and address or ""
end
return {recover_notice = recover_notice}
""", encoding="utf-8")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/fixed_notice_recovery.lua",
                    root / "fixed_notice_recovery.lua")
    service_recovery_packs(root, model)
    default = behavior_script(base, "world.initialized-computers").read_text()
    custom = """local function f(new_world)
 host.company("Lua Company", "", "", 7, 3, -2, 4, false)
 host.computer("127.0.0.1", "Lua Home", "Lua Company", 0, 0, 0, 0, true, true, false)
 host.role("gateway", "127.0.0.1")
 local address = "128.185.0.4"
 host.computer(address, "Lua Server", "Lua Company", 12, 9, 3, 17, false, false, false)
 host.system(address, 19, 2, false)
 host.account(address, "Lua Member", "Lua Code", 7)
 host.account_field(address, "Lua Member", "Tag", "Lua field")
 host.role("uplink-test", address)
 host.random(7, 7); host.random31()
 return nil
end
return {initialize=f}"""
    sources = {
        "custom": custom,
        "empty": "return {initialize=function(n) return nil end}",
        "paths": default.replace("data/wordlist.txt", "data/custom-words.txt"),
        "cached": default.replace("local pool = words()", 'host.resource("data/wordlist.txt"); local pool = words()'),
        "module-error": 'error("initialized-private-marker")',
        "module-host": "host.agent_code();" + default,
        "late-error": custom.replace("return nil", 'error(host.agent_code() .. "initialized-private-marker")'),
        "bad-resource": default.replace("data/wordlist.txt", "data/../words.txt"),
        "outside-resource": default.replace("data/wordlist.txt", "graphics/words.txt"),
        "double-company": custom.replace('host.random(7, 7)', 'host.company("Lua Company", "", "", 0, 0, 0, 0, false);host.random(7, 7)'),
        "old-computer": custom.replace('host.system(address, 19, 2, false)', 'host.system("10.20.30.41", 19, 2, false)'),
        "old-account": custom.replace('host.account_field(address,', 'host.account_field("10.20.30.41",'),
        "missing-host": custom.replace('local address = "128.185.0.4"', 'local address = "absent"'),
        "double-computer": custom.replace('host.random(7, 7)', 'host.computer(address,"Duplicate","Lua Company",0,0,0,0,true,true,false);host.random(7, 7)'),
        "missing-owner": custom.replace('host.company("Lua Company",', 'host.company("Other Company",'),
        "double-role": custom.replace('host.random(7, 7)', 'host.role("gateway","127.0.0.1");host.random(7, 7)'),
        "unknown-role": custom.replace('"uplink-test"', '"unknown-role"'),
        "duplicate-address": custom.replace('host.role("uplink-test", address)', 'host.role("uplink-test", "127.0.0.1")'),
        "bad-password": custom.replace('"Lua Code"', '""'),
        "bad-field": custom.replace('"Tag", "Lua field"', '"Security", "-1"'),
        "missing-account": custom.replace('host.account_field(address, "Lua Member"', 'host.account_field(address, "absent"'),
        "budget": "return {initialize=function(n) while true do end end}",
        "return-type": "return {initialize=function(n) return 1 end}",
        "feature": custom, "signature": custom, "schema": custom,
    }
    marker = 'host.system(address, 19, 2, false)'
    sources['revelation'] = custom.replace(marker, 'host.revelation_version(address, 1.25); ' + marker)
    for name, call in {
        'revelation-negative': 'host.revelation_version(address, -1.0)',
        'revelation-overflow': 'host.revelation_version(address, 1001.0)',
        'revelation-inexact': 'host.revelation_version(address, 1.1)',
        'revelation-duplicate': 'host.revelation_version(address, 0.0); host.revelation_version(address, 0.0)',
        'revelation-foreign': 'host.revelation_version("10.20.30.41", 0.0)',
        'revelation-no-feature': 'host.revelation_version(address, 0.0)',
    }.items():
        sources[name] = custom.replace(marker, call + '; ' + marker)
    for name, expression in {"cypher-custom":"17", "cypher-negative":"-1", "cypher-overflow":"2147483648",
                             "cypher-float":"1.5", "cypher-string":'"private"',
                             "cypher-host":"host.random31()"}.items():
        sources[name] = default.replace("function() return 300 end", "function() return " + expression + " end")
    sources["cypher-budget"] = default.replace("function() return 300 end", "function() while true do end end")
    sources["cypher-signature"] = default
    for name, source in sources.items():
        if "administration_cypher" not in source:
            source = source.replace("return {initialize=", "return {administration_cypher=function()return 300 end,initialize=", 1)
        if "password_challenges" not in source:
            source = source.replace("return {", "return {password_challenges=function(n)return nil end,", 1)
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        if name != "feature": manifest["requires"].append("initialized-computers-v3")
        if name != "revelation-no-feature": manifest["requires"].append("computer-revelation-v1")
        declaration = copy.deepcopy(model["behaviors"]["world.initialized-computers"])
        declaration["script"] = "scripts/flow.lua"
        if name == "signature": declaration["exports"]["initialize"]["arguments"] = []
        if name == "cypher-signature": declaration["exports"]["administration_cypher"]["arguments"] = ["boolean"]
        if name == "schema": declaration["state_schema"] = 1
        manifest["behaviors"] = {"initialized": declaration}
        manifest["replacements"] = {"hacker-elite:world.initialized-computers": "initialized"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)
    vectors = []
    for seed in [1, 2, 12345, 0xffffffff, *range(10, 110)]:
        expected = reference([computer()], seed)
        vectors.append({"seed": seed, "password": expected["passwords"][0][2], "after": expected["after"]})
    write_json(root / "vectors.json", vectors)
    (root / "words.bin").write_bytes(WORDS)
    large = (b"alpha\nbravo\ncharlie\n" * 4000)[:65536]
    (root / "large-words.bin").write_bytes(large)
    write_json(root / "large-vector.json", reference([computer()], 12345, words=large))


if __name__ == "__main__":
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite initialized ") as directory:
        root = Path(directory)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        subprocess.run(command, check=True, timeout=120)
        before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "saved").iterdir()}
        subprocess.run([*command, "--restart"], check=True, timeout=60)
        after = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / "saved").iterdir()}
        assert before == after, "Known initialized preparation rewrote stored facts"
