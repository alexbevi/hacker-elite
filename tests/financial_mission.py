# SPDX-License-Identifier: GPL-3.0-or-later
"""Financial predicates, Lua-authored objectives and checked deferred claims."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    default = behavior_script(base, "missions.financial-query").read_text()
    # Claim fixtures have no retail land mask. Opening generation has separate coverage.
    folder = root / "opening"
    pack = gameplay_pack(folder)
    pack["id"] = "org.example.financial-opening"
    pack["dependencies"] = {"hacker-elite": model["version"]}
    pack["requires"].append("mission-generation-v18")
    declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
    declaration["script"] = "scripts/flow.lua"
    pack["behaviors"] = {"generation": declaration}
    pack["replacements"] = {"hacker-elite:missions.generate": "generation"}
    generation = behavior_script(base, "missions.generate").read_text()
    initial = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end,'
    assert generation.count(initial) == 1
    (folder / declaration["script"]).write_text(generation.replace(initial, 'initialize=function() return nil end,'))
    write_json(folder / "manifest.json", pack)
    sources = {
        "custom": 'return {evaluate=function(_,body) return host.contains(body,"Lua approved") and "completed" or "inaccurate" end}',
        "fresh": 'local calls=0;return {evaluate=function() calls=calls+1;assert(calls==1);return "completed" end}',
        "observations": 'return {evaluate=function(to,body,contact,description,bank,account,mode) assert(to==contact and description=="Financial claim" and bank=="10.20.30.41" and account==50 and mode=="Balance");assert(host.account_known() and host.balance()==-200 and host.loan()==3000);return "completed" end}',
        "deny": 'return {evaluate=function() return "inaccurate" end}',
        "reject": 'return {evaluate=function() return "rejected" end}',
        "late": 'return {evaluate=function(_,_,_,_,_,account) if account==3 then error("financial-private-marker") end return "completed" end}',
        "failure": 'return {evaluate=function() error("financial-private-marker") end}',
        "module": 'error("financial-private-marker")',
        "module-host": 'host.account_known();return {evaluate=function()return "completed" end}',
        "invalid": 'return {evaluate=function()return "maybe" end}',
        "type": 'return {evaluate=function()return true end}',
        "budget": 'return {evaluate=function()while true do end end}',
        "host-budget": 'return {evaluate=function()for i=1,10000 do host.account_known() end return "completed" end}',
        "arity": 'return {evaluate=function()host.balance(1);return "completed" end}',
        "missing": 'return {evaluate=function()host.balance();return "completed" end}',
        "mutation": 'return {evaluate=function()host.pay(500);return "completed" end}',
        "trace-observations": 'return {evaluate=function(to,body,contact,description,bank,account,mode,receiver) assert(mode=="TraceTransfer" and receiver=="Élodie SMITH" and account==50 and bank=="10.20.30.41");assert(host.account_known() and host.balance()==-200 and host.loan()==3000);return host.ascii_contains(body,receiver) and "completed" or "not-responsible" end}',
        "ascii-utf8": 'return {evaluate=function()host.ascii_contains(string.char(255),"x");return "completed" end}',
        "ascii-nul": 'return {evaluate=function()host.ascii_contains("abc",string.char(0));return "completed" end}',
        "ascii-large": 'return {evaluate=function()host.ascii_contains(string.rep("x",32769),"x");return "completed" end}',
        "old-feature": default,
        "utf8": 'return {evaluate=function()host.contains(string.char(255),"x");return "completed" end}',
        "large": 'return {evaluate=function()host.contains(string.rep("x",32769),"x");return "completed" end}',
        **{name: default for name in ["feature", "schema", "signature", "extra-export", "no-gameplay"]},
    }
    for name, source in sources.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["dependencies"] = {"hacker-elite": model["version"]}
        if name != "feature":
            pack["requires"].append("financial-mission-v1" if name == "old-feature" else "financial-mission-v2")
        if name == "no-gameplay":
            pack["requires"].remove("behaviors-v1")
        declaration = copy.deepcopy(model["behaviors"]["missions.financial-query"])
        declaration["script"] = "scripts/flow.lua"
        if name == "schema": declaration["state_schema"] = 1
        if name == "signature": declaration["exports"]["evaluate"]["arguments"] = ["string"]
        if name == "extra-export": declaration["exports"]["extra"] = copy.deepcopy(declaration["exports"]["evaluate"])
        pack["behaviors"] = {"query": declaration}
        pack["replacements"] = {"hacker-elite:missions.financial-query": "query"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/flow.lua").write_text(source)

    folder = root / "reward"
    pack = gameplay_pack(folder)
    pack["id"] = "org.example.financial-reward"
    pack["dependencies"] = {"hacker-elite": model["version"]}
    pack["requires"].append("world-mail-v8")
    declaration = copy.deepcopy(model["behaviors"]["world.mail"])
    declaration["script"] = "scripts/flow.lua"
    pack["behaviors"] = {"mail": declaration}
    pack["replacements"] = {"hacker-elite:world.mail": "mail"}
    write_json(folder / "manifest.json", pack)
    source = behavior_script(base, "world.mail").read_text()
    assert source.count('local amount, body = payment, "completed.full"') == 1
    (folder / "scripts/flow.lua").write_text(source.replace('local amount, body = payment, "completed.full"',
        'local amount, body = payment + 17, "completed.full"'))

    for name in ["board", "board-missing", "board-mode", "board-duplicate", "board-number", "board-phase",
                 "board-trace", "board-trace-empty", "board-trace-long", "board-trace-utf8", "board-trace-nul",
                 "board-trace-duplicate", "board-trace-number", "board-trace-phase", "board-trace-wrong-type"]:
        folder = root / name
        pack = gameplay_pack(folder)
        pack["dependencies"] = {"hacker-elite": model["version"]}
        pack["requires"].append("mission-board-v6")
        pack["requires"].append("messageformat-v1")
        declaration = copy.deepcopy(model["behaviors"]["missions.board"])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"board": declaration}
        pack["replacements"] = {"hacker-elite:missions.board": "board"}
        write_json(folder / "manifest.json", pack)
        write_json(folder / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
            "employer": message("Fixture Company"), "description": message("Financial claim"),
            "details": {"text": "Send to {contact}", "format": "icu-mf1", "arguments": {"contact": "string"}}, "public": message("Financial offer")}})
        source = behavior_script(base, "missions.board").read_text()
        body = '''host.bank()
        for _,mode in ipairs({"Balance","Loan"}) do
          local id=host.offer(date,0,0,3,5,101,"org.example.flow:employer","contact@Fixture", "org.example.flow:description","org.example.flow:public","org.example.flow:details","10.20.30.41","","")
          host.offer_financial(id,50,mode)
          host.offer_link(id,"10.20.30.41")
        end
        return nil'''
        if name == "board-missing": body = body.replace('host.offer_financial(id,50,mode)', '')
        if name == "board-mode": body = body.replace('id,50,mode', 'id,50,"TraceTransfer"')
        if name == "board-number": body = body.replace('id,50,mode', 'id,2147483648,mode')
        if name == "board-duplicate": body = body.replace('host.offer_financial(id,50,mode)', 'host.offer_financial(id,50,mode);host.offer_financial(id,50,mode)')
        if name.startswith("board-trace"):
            body = body.replace('ipairs({"Balance","Loan"})', 'ipairs({"TraceTransfer"})').replace('host.offer_financial(id,50,mode)', 'host.offer_financial_trace(id,50,"Élodie SMITH")')
            if name == "board-trace-empty": body = body.replace('"Élodie SMITH"', '""')
            if name == "board-trace-long": body = body.replace('"Élodie SMITH"', 'string.rep("x",64)')
            if name == "board-trace-utf8": body = body.replace('"Élodie SMITH"', 'string.char(255)')
            if name == "board-trace-nul": body = body.replace('"Élodie SMITH"', '"Name"..string.char(0)')
            if name == "board-trace-duplicate": body = body.replace('host.offer_financial_trace(id,50,"Élodie SMITH")', 'host.offer_financial_trace(id,50,"Élodie SMITH");host.offer_financial(id,50,"Balance")')
            if name == "board-trace-number": body = body.replace('id,50,"Élodie SMITH"', 'id,-2147483649,"Élodie SMITH"')
            if name == "board-trace-wrong-type": body = body.replace('host.offer(date,0,0,3,', 'host.offer(date,0,0,4,')
        initialization = "  host.bank()\n  return nil"
        assert source.count(initialization) == 1
        source = source.replace(initialization, body)
        if name == "board-phase": source = 'host.offer_financial(1,50,"Balance")\n' + source
        if name == "board-trace-phase": source = 'host.offer_financial_trace(1,50,"Name")\n' + source
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite financial claims ") as directory:
        root = Path(directory)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        for suffix in [[], ["restart"]]:
            before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for home in root.glob("*-profiles") for p in home.iterdir() if p.is_file()}
            result = subprocess.run([*command, *suffix], capture_output=True, text=True, timeout=150)
            print(result.stdout, end="", flush=True)
            assert "financial-private-marker" not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for home in root.glob("*-profiles") for p in home.iterdir() if p.is_file()}, "Read-only continuation wrote profiles"
