# SPDX-License-Identifier: GPL-3.0-or-later
"""Check native trace arithmetic with a rational x87 model and replacement packs."""
import copy
from fractions import Fraction
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from extended_float import rounded
from gameplay_pack_fixture import behavior_script, gameplay_pack
from password_breaker import Random31


def e(value):
    return rounded(Fraction(value), 64)


def delay(kind, speed, action, account):
    if account == -1:
        if action >= 5:
            speed = int(e(speed * Fraction.from_float(0.1)))
    else:
        if account != 1:
            speed = int(e(speed * Fraction.from_float(0.7)))
        if kind == 4:
            speed *= 4
        if account == 1 and kind == 8:
            speed = int(e(speed * Fraction.from_float(1.6)))
    return max(2, speed)


def variance(base, rng):
    stored = Fraction(0)
    for _ in range(12):
        live = e(e(Fraction(rng.draw(), 2147483648)) + stored)
        stored = rounded(live, 24, -126)
    normal = e(e(e(Fraction(10, 3)) * e(live - 6)) + 0)
    normal = max(Fraction(-10), min(Fraction(10), normal))
    return int(e(base * e(e(normal + 100) / 100)))


def references():
    source = random.Random(0x81655c0)
    records = []
    for kind in [0, 4, 8]:
        for speed in [0, 2, 5, 10, 15, 30, 100, 300]:
            for action in [0, 1, 5, 9]:
                for account in [-1, 0, 1, 5, 2147483647]:
                    seed = source.randrange(1, 2**32)
                    rng = Random31(seed)
                    nominal = delay(kind, speed, action, account)
                    deadline = 1 + variance(nominal, rng)
                    records.append(dict(type=kind, speed=speed, action=action, account=account, seed=seed,
                        expected=dict(active=True,cursor=1,deadline=deadline,monitor=0,index=0,scan_due=0,
                                      flagged=-1,next_update=3,caught=True,remaining=nominal,random=rng.state)))
    return records


def fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["world.security"]
    publish = 'host.publish(a,p,d,m,i,s,f,w,false,0)'
    bad = {
        "missing": "",
        "partial": 'host.random31(); error(n)',
        "duplicate": publish + "; " + publish,
        "cursor": 'host.publish(a,256,d,m,i,s,f,w,false,0)',
        "date": 'host.publish(a,p,-1,m,i,s,f,w,false,0)',
        "monitor": 'host.publish(a,p,d,3,i,s,f,w,false,0)',
        "flagged": 'host.publish(a,p,d,2,i,s,64,w,false,0)',
        "caught": 'host.publish(false,p,d,m,i,s,f,w,true,0)',
        "remaining": 'host.publish(a,p,d,m,i,s,f,w,false,-1)',
        "budget": 'while true do end',
        "heap": 'local large=string.rep("x",9000000); error(large)',
        "index": 'host.account(256)',
        "late-error": publish + '; host.random31(); error(n)',
        "late-random": publish + '; host.random31()',
        "no-description": publish,
        "duplicate-description": publish,
        "too-many-systems": publish,
        "bad-action": publish,
        "describe-random": publish,
        "signature": publish,
        "schema": publish,
        "module-host": publish,
        "idle-result": publish,
        "idle-host": publish,
        "idle-budget": publish,
        "file-target-result": publish,
        "file-target-random": publish,
        "file-target-math": publish,
        "file-target-publish": publish,
        "file-target-account": publish,
        "file-target-route": publish,
        "file-target-description": publish,
        "file-target-index": publish,
        "file-target-budget": publish,
        "file-target-error": publish,
        "file-target-context": publish,
        "file-target-signature": publish,
        "file-target-missing": publish,
    }
    for name, body in bad.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["requires"].append("world-security-v10")
        manifest["dependencies"] = {"org.hackerelite.base":"0.1.0"}
        selected = copy.deepcopy(declaration)
        selected["script"] = "scripts/flow.lua"
        if name == "signature":
            selected["exports"]["evaluate"]["arguments"] = ["string"]
        if name == "schema":
            selected["state_schema"] = 1
        if name == "file-target-signature":
            selected["exports"]["file_target_allowed"]["arguments"] = ["integer"]
        if name == "file-target-missing":
            del selected["exports"]["file_target_allowed"]
        manifest["behaviors"] = {"security": selected}
        manifest["replacements"] = {"org.hackerelite.base:world.security":"security"}
        describe = 'host.computer(0,30,1)'
        if name == "no-description":
            describe = ''
        elif name == "duplicate-description":
            describe += '; host.unavailable()'
        elif name == "too-many-systems":
            describe += '; for _=1,65 do host.system(4,1,true,false) end'
        elif name == "bad-action":
            describe = 'host.computer(0,30,32)'
        elif name == "describe-random":
            describe = 'host.random31()'
        prefix = 'host.trace_speed(); ' if name == "module-host" else ''
        idle = {"idle-result": "return -1", "idle-host": "host.random31(); return w",
                "idle-budget": "while true do end"}.get(name, "return w")
        permission = {
            "file-target-result": "return 1",
            "file-target-random": "host.random31(); return true",
            "file-target-math": "host.ext_integer(2); return true",
            "file-target-publish": "host.publish(false,0,0,0,0,0,-1,0,false,0); return true",
            "file-target-account": "host.account(0); return true",
            "file-target-route": "host.route_size(); return true",
            "file-target-description": "host.system(2,1,true,false); return true",
            "file-target-index": "host.system_type(64); return true",
            "file-target-budget": "while true do end",
            "file-target-error": 'error("permission failed")',
            "file-target-context": "return host.computer_type()==7 and host.trace_speed()==-1 and host.trace_action()==0 and host.system_count()==2 and host.system_type(1)==2 and host.system_enabled(1) and not host.system_bypassed(1)",
        }.get(name, "return true")
        script = (prefix + 'return {describe=function() ' + describe + '; return nil end, '
                  'evaluate=function(e,t,n,a,p,d,m,i,s,f,w) ' + body + '; return nil end, idle=function(t,w) ' + idle + ' end, file_target_allowed=function() ' + permission + ' end, log_target_allowed=function() ' + permission + ' end}')
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)
    for feature in ["world-security-v3", "world-security-v4", "world-security-v5", "world-security-v6", "world-security-v7", "world-security-v8", "world-security-v9"]:
        retired = root / ("retired-" + feature.rsplit("-", 1)[1])
        manifest = gameplay_pack(retired)
        manifest["requires"].append(feature)
        write_json(retired / "manifest.json", manifest)
    source = behavior_script(base, "world.security").read_text()
    for name, script in {
        "saved-custom": source.replace("host.trace_speed()", "host.trace_speed() + 25", 1),
        "saved-index": source.replace("host.system_type(i)", "host.system_type(64)", 1),
        "saved-error": source.replace("if host.has_computer() then", 'if host.has_computer() then error("saved facts failed");'),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["requires"].append("world-security-v10")
        manifest["dependencies"] = {"org.hackerelite.base": "0.1.0"}
        manifest["behaviors"] = {"rule": copy.deepcopy(declaration)}
        manifest["behaviors"]["rule"]["script"] = "scripts/flow.lua"
        manifest["replacements"] = {"org.hackerelite.base:world.security": "rule"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = (Path(sys.argv[sys.argv.index("--rule-pack")+1]).resolve() if "--rule-pack" in sys.argv
               else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.security")
    with tempfile.TemporaryDirectory(prefix="hacker élite security ") as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / "reference.json", references())
        result = subprocess.run([str(contract),str(data),str(base),str(root),str(example)],
                                cwd=root,capture_output=True,encoding="utf-8",timeout=150,check=False)
        assert "security-private-name" not in result.stdout + result.stderr
        print(result.stdout,end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
