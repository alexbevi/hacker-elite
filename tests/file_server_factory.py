# SPDX-License-Identifier: GPL-3.0-or-later
"""Native empty-server reuse, map retries and atomic selected world creation."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def draw(seed, maximum):
    seed ^= seed >> 13
    seed ^= (seed << 21) & 0xffffffff
    seed ^= seed >> 11
    return seed, ((seed * 0xDEADBF03) & 0xffffffff) % (maximum + 1)


def scaled(seed, bound):
    seed, raw = draw(seed, 0x7fffffff)
    return seed, raw * bound // (1 << 31)


def location(case, occupied):
    seed = case.get("seed", 1)
    for attempt in range(33):
        while True:
            seed, x = scaled(seed, 593)
            seed, y = scaled(seed, 314)
            if not case.get("alternating") or (x % 2 == 0 and y % 3 == 0):
                break
        if not any(abs(x-a) <= 1 and abs(y-b) <= 1 for a,b in occupied):
            break
    parts = []
    for _ in range(4):
        seed, value = scaled(seed, 1000)
        parts.append(value)
    return seed, x, y, ".".join(str(v) for v in reversed(parts))


DEFAULT_COMPUTER = 'host.computer("77.8.9.10", company .. " File Server", company, "org.hackerelite.base:world.computer.file-server", "org.hackerelite.base:world.company.name", 10, 20, false, 0, false, 0, 0, 1, 1, true, true);'


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    bodies = {
        "reuse": 'return host.computer_named("Fixture Internal")',
        "custom": 'host.random(0,999);host.computer("77.8.9.10",company .. " Drop",company,"org.example.file-server:label","org.hackerelite.base:world.company.name",593,314,true,2,true,2,42,7,9,false,false);host.bank("77.8.9.10",7);return "77.8.9.10"',
        "late": DEFAULT_COMPUTER + 'host.bank("77.8.9.10",100);error("file-server-private-marker")',
        "no-bank": DEFAULT_COMPUTER + 'return "77.8.9.10"',
        "different": DEFAULT_COMPUTER + 'host.bank("77.8.9.10",100);return "10.20.30.41"',
        "duplicate": DEFAULT_COMPUTER + DEFAULT_COMPUTER.replace('77.8.9.10','77.8.9.11') + 'return "77.8.9.10"',
        "existing-bank": 'host.bank("10.20.30.41",5);return "10.20.30.41"',
        "wrong-company": DEFAULT_COMPUTER.replace(', company,', ', "Other Company",') + 'return "77.8.9.10"',
        "duplicate-address": DEFAULT_COMPUTER.replace('77.8.9.10','10.20.30.41') + 'return "10.20.30.41"',
        "duplicate-name": DEFAULT_COMPUTER.replace('company .. " File Server"', '"Fixture Internal"') + 'host.bank("77.8.9.10",100);return "77.8.9.10"',
        "bad-catalog": DEFAULT_COMPUTER.replace('org.hackerelite.base:world.computer.file-server','org.hackerelite.base:missing') + 'host.bank("77.8.9.10",100);return "77.8.9.10"',
        "bad-capacity": DEFAULT_COMPUTER + 'host.bank("77.8.9.10",-1);return "77.8.9.10"',
        "unavailable": 'return "77.8.9.10"',
        "resource": 'return host.resource("data/wordlist.txt")',
        "account": 'host.account("10.20.30.41","x","x",3);return "10.20.30.41"',
        "world": 'host.world();return "10.20.30.41"',
        "budget": 'while true do end',
        "heap": 'return string.rep("x",9000000)',
    }
    for name in [*bodies, "module", "feature", "signature"]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.file-server"
        manifest["requires"].append("messageformat-v1")
        if name != "feature": manifest["requires"].append("file-server-v1")
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["world.file-server"])
        declaration["script"] = "scripts/server.lua"
        if name == "signature": declaration["exports"]["create"]["arguments"] = ["boolean"]
        manifest["behaviors"] = {"server": declaration}
        manifest["replacements"] = {"org.hackerelite.base:world.file-server":"server"}
        write_json(folder / "manifest.json", manifest)
        write_json(folder / "locales/en.json", {"format_version":1,"locale":"en","messages":{
            "label":{"format":"icu-mf1","text":"{company} Drop","arguments":{"company":"string"}}}})
        source = 'return {file_server=function(company) ' + bodies.get(name, 'return "10.20.30.41"') + ' end}'
        if name == "module": source = 'host.computer_named("Fixture Internal");' + source
        (folder / "scripts/server.lua").write_text(source)


def cases():
    values = [dict(seed=seed, alternating=alternating) for seed in [1,2,3,7,42,12345,0xffffffff] for alternating in [False,True]]
    for count in [32,33]:
        seed, points = 12345, []
        for _ in range(count):
            seed,x = scaled(seed, 593);seed,y = scaled(seed, 314);points.append([x,y])
        values.append(dict(seed=12345,occupied=points))
    values += [dict(reuse=index,missing_mask=True) for index in [0,1]]
    values += [dict(reuse=index,reuse_display=display,missing_mask=True) for index in [0,1] for display in [0,1,2]]
    values += [dict(reuse=1,suffix=" file server"),dict(company="A"*51),dict(company="A"*52)]
    values += [dict(**{key:True}) for key in ["cancelled","cancel_mask","missing_mask","throw_mask","bad_mask","water","full","unknown","unknown_company"]]
    values += [dict(provider=name,missing_mask=True) for name in ["reuse","custom","late","no-bank","different","duplicate","existing-bank","wrong-company","duplicate-address","duplicate-name","bad-catalog","bad-capacity","unavailable","resource","account","world","budget","heap","module","feature","signature"]]
    return values


if __name__ == "__main__":
    binary,data,base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite file server ") as directory:
        root=Path(directory);fixtures(root,base);vectors=cases();write_json(root/"cases.json",vectors)
        outputs=[]
        for option in [[],["--logging"]]:
            result=subprocess.run([str(binary),str(data),str(base),str(root),*option],capture_output=True,text=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert not result.stderr,result.stderr
            outputs.append(json.loads(result.stdout))
        assert outputs[0]==outputs[1],"Tracing changed file server creation or RNG"
        for case,actual in zip(vectors,outputs[0],strict=True):
            provider=case.get("provider")
            if provider=="reuse" or ("reuse" in case and "suffix" not in case):
                assert not actual["created"] and actual["seed"]==case.get("seed",1) and actual["reads"]==0
                assert actual["address"]==("10.20.30.41" if provider=="reuse" or case["reuse"]==1 else "10.20.30.40")
                if "reuse_display" in case:
                    assert actual["display"] == case["reuse_display"], (case, actual)
                continue
            error=not provider and (any(case.get(k) for k in ["cancelled","cancel_mask","missing_mask","throw_mask","bad_mask","water","full","unknown","unknown_company"]) or len(case.get("company",""))>51)
            if error or (provider and provider!="custom"):
                assert actual.get("error"),(case,actual)
                if case.get("cancelled") or case.get("cancel_mask"): assert actual["failure"]==4,(case,actual)
                if provider=="budget": assert actual["failure"]==1,(case,actual)
                if provider=="heap": assert actual["failure"]==2,(case,actual)
                continue
            assert actual["created"],(case,actual)
            company=case.get("company","Fixture Company")
            if provider=="custom":
                seed,_=draw(1,999)
                expected=dict(address="77.8.9.10",seed=seed,reads=0,name=company+" Drop",caption=company+" Drop",owner=company,
                    x=593,y=314,listed=True,display=2,targetable=True,type=2,speed=42,action=7,difficulty=9,running=False,open=False,capacity=7)
            else:
                seed,x,y,address=location(case,actual["occupied"])
                expected=dict(address=address,seed=seed,reads=1,name=company+" File Server",caption=company+" File Server",owner=company,
                    x=x,y=y,listed=False,display=1,targetable=False,type=0,speed=0,action=1,difficulty=1,running=True,open=True,capacity=100)
            assert actual==dict(expected,created=True,occupied=actual["occupied"]),(case,actual,expected)
        print(len(vectors),"file server default/custom creation, reuse, bounded failure and saved-candidate checks passed")
