# SPDX-License-Identifier: GPL-3.0-or-later
"""Compare cracking with a rational x87/store model and selected replacements."""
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
from gameplay_pack_fixture import gameplay_pack


class Random31:
    def __init__(self, state):
        self.state = state or 1

    def draw(self):
        self.state ^= self.state >> 13
        self.state ^= (self.state << 21) & 0xffffffff
        self.state ^= self.state >> 11
        return ((self.state * 0xdeadbf03) & 0xffffffff) % 2147483648


def e(value):
    return rounded(Fraction(value), 64)


def variance(base, rng):
    stored = Fraction(0)
    for _ in range(12):
        live = e(e(Fraction(rng.draw(), 2147483648)) + stored)
        stored = rounded(live, 24, -126)
    normal = e(e(e(Fraction(15, 3)) * e(live - 6)) + 0)
    normal = max(Fraction(-15), min(Fraction(15), normal))
    return int(e(Fraction(base) * e(e(normal + 100) / 100)))


MODIFIERS = [Fraction(0), Fraction(2), Fraction(3, 2), Fraction.from_float(float.fromhex("0x1.333334p0")),
             Fraction(1), Fraction(1), Fraction.from_float(float.fromhex("0x1.ccccccp-1")),
             Fraction.from_float(float.fromhex("0x1.666666p-1")), Fraction(1, 2), Fraction(1, 2), Fraction(1, 2)]


def target(secret, difficulty, security, locked, rng):
    nominal = int(e(difficulty * MODIFIERS[security]))
    return dict(nominal=nominal, threshold=-1 if nominal == -1 else variance(nominal, rng),
                counter=0, locked=locked, guess=(b"x" * len(secret.encode())).hex())


def advance(secret, current, work, visible, alive, rng):
    result = current.copy()
    guess = bytearray.fromhex(result["guess"])
    secret = secret.encode()
    events, status = 0, "active"
    if not visible or not secret or work == 0:
        return result, "idle", events
    for _ in range(work):
        if not alive:
            status = "retired"
            break
        if result["locked"] >= len(secret):
            status = "complete"
            break
        result["counter"] = ((result["counter"] + 1 + 2147483648) % 4294967296) - 2147483648
        if result["threshold"] != -1 and result["counter"] >= result["threshold"]:
            guess[result["locked"]] = secret[result["locked"]]
            result["locked"] += 1
            events += 1
            result["threshold"] = variance(result["nominal"], rng)
            result["counter"] = 0
        for i in range(result["locked"], len(secret)):
            guess[i] = 97 + (rng.draw() * 26 // 2147483648)
    result["guess"] = guess.hex()
    return result, status, events


def references():
    source = random.Random(0x80d64e0)
    records = []
    for security in range(11):
        for difficulty in [-900000000, -30, -2, -1, 0, 1, 30, 300, 900000000]:
            seed, locked = source.randrange(1, 2**32), source.randrange(64)
            rng = Random31(seed)
            result = target("rosebud", difficulty, security, locked, rng)
            records.append(dict(kind="target", secret="rosebud", difficulty=difficulty, security=security,
                                locked=locked, random=seed,
                                expected=dict(result, random=rng.state, status="active", events=0)))
    for secret in ["", "abc", "é", "x" * 63]:
        for difficulty in [-900000000, -30, -2, -1, 0, 1, 70, 300, 900000000]:
            seed, locked = source.randrange(1, 2**32), source.randrange(64)
            rng = Random31(seed)
            result = dict(nominal=difficulty, threshold=-1 if difficulty == -1 else variance(difficulty,rng),
                          counter=0, locked=locked, guess=(b"x"*len(secret.encode())).hex())
            records.append(dict(kind="password", secret=secret, difficulty=difficulty, locked=locked, random=seed,
                                expected=dict(result,random=rng.state,status="active",events=0)))
    for difficulty in [-2147483648,2147483647]:
        seed = next(seed for seed in range(1,100) if -2147483648 <= variance(difficulty,Random31(seed)) <= 2147483647)
        rng=Random31(seed)
        result=dict(nominal=difficulty,threshold=variance(difficulty,rng),counter=0,locked=0,guess="78")
        records.append(dict(kind="password",secret="a",difficulty=difficulty,locked=0,random=seed,
                            expected=dict(result,random=rng.state,status="active",events=0)))
    # Includes last-byte variance before completion, partial UTF-8, counter wrap,
    # impossible targets, retained retarget cursors, pause/hidden and zero work.
    for secret, nominal, threshold, counter, locked, work, visible, alive in [
        ("", 70, 70, 0, 0, 128, True, True), ("", 70, 70, 0, 63, 10, True, False),
        ("a", 0, 0, 0, 0, 1, True, True), ("a", 0, 0, 0, 0, 2, True, True),
        ("é", 0, 0, 0, 0, 1, True, True), ("é", 0, 0, 0, 0, 3, True, True),
        ("a", 30, 30, 0, 63, 1, True, True),
        ("abc", -1, -1, 2147483647, 0, 2, True, True),
        ("abc", 30, 2147483647, 2147483647, 0, 1, True, True),
        ("abc", -20, -20, 0, 0, 3, True, True),
        ("abc", 30, 30, 0, 0, 300, False, True),
        ("abc", 30, 30, 0, 0, 0, True, False),
        ("abc", 30, 30, 0, 0, 300, True, False),
        ("x" * 63, 0, 0, 0, 0, 128, True, True),
        ("ab", -1, -1, 0, 0, 257, True, True),
        ("x" * 63, -1, -1, 0, 0, 257, True, True),
    ]:
        current = dict(nominal=nominal, threshold=threshold, counter=counter, locked=locked,
                       guess=(b"x" * len(secret.encode())).hex())
        rng = Random31(12345)
        result, status, events = advance(secret, current, work, visible, alive, rng)
        records.append(dict(kind="advance", secret=secret, progress=current, work=work, visible=visible, alive=alive,
                            random=12345, expected=dict(result, random=rng.state, status=status, events=events)))
    for _ in range(100):
        secret = source.choice(["rosebud", "private-cracking-key", "clé", "s" * 63])
        seed = source.randrange(1, 2**32)
        rng = Random31(seed)
        current = target(secret, source.choice([0, 1, 30, 300]), source.randrange(11), 0, rng)
        seed = rng.state
        work = source.randrange(1, 600)
        result, status, events = advance(secret, current, work, True, True, rng)
        records.append(dict(kind="advance", secret=secret, progress=current, work=work, visible=True, alive=True,
                            random=seed, expected=dict(result, random=rng.state, status=status, events=events)))
    return records


def fixtures(root, base):
    behaviors = json.loads((base / "manifest.json").read_text())["behaviors"]
    good = 'host.publish(n,t,c,l,g,"active",0); return nil'
    bodies = {
        "missing": "return nil",
        "partial": 'host.random31(); host.publish(n,t,c,l,g,"active",0); error("private-cracking-key")',
        "duplicate": good.replace("return nil", 'host.publish(n,t,c,l,g,"active",0); return nil'),
        "extent": 'host.publish(n,t,c,l,g.."x","active",0); return nil',
        "locked": 'host.publish(n,t,c,64,g,"active",0); return nil',
        "events": 'host.publish(n,t,c,l,g,"active",64); return nil',
        "aggregate": 'host.random31(); host.publish(n,t,c,l,g,"active",63); return nil',
        "status": 'host.publish(n,t,c,l,g,"unknown",0); return nil',
        "integer": 'host.publish(2147483648,t,c,l,g,"active",0); return nil',
        "wrong-result": good.replace("return nil", "return true"),
        "budget": "while true do end",
        "scratch": "host.ext_store_float(-1); return nil",
        "late": 'host.random31(); if c >= 128 then error("private-cracking-key") end; host.publish(n,t,c+w,l,g,"active",0); return nil',
        "feature": good, "signature": good, "schema": good, "module-host": good,
        "stale": 'host.ext_store_float(saved); ' + good,
    }
    for name, body in bodies.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.215.0"}
        if name != "feature":
            manifest["requires"].append("password-breaker-v2")
        declaration = copy.deepcopy(behaviors["tasks.password-breaker"])
        declaration["script"] = "scripts/flow.lua"
        if name == "signature":
            declaration["exports"]["target"]["arguments"] = ["string"]
        if name == "schema":
            declaration["state_schema"] = 1
        manifest["behaviors"] = {"cracking": declaration}
        manifest["replacements"] = {"org.hackerelite.base:tasks.password-breaker": "cracking"}
        start = 'host.publish(30,30,0,l,string.rep("x",#s),"active",0); return nil'
        prefix = ""
        if name == "stale":
            prefix, start = "local saved; ", "saved=host.ext_integer(1); " + start
        if name == "module-host":
            prefix = "host.random31(); "
        source = prefix + "return {password=function(s,d,l) " + start + "; end,target=function(s,d,k,l) " + start + "; end, advance=function(s,n,t,c,l,g,w,v,a) " + body + "; end}"
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)
    credentials = {
        "credential-grant": 'host.grant(n,5)',
        "credential-duplicate": 'host.credential(n,k,5,300); host.deny()',
        "credential-partial": 'host.credential(n,k,5,300); error(k)',
        "credential-missing": "",
        "credential-level": 'host.credential(n,k,-1,300)',
        "credential-code": 'host.credential(n,string.char(255),5,300)',
        "credential-difficulty": 'host.credential(n,k,5,2147483648)',
        "credential-budget": "while true do end",
        "login-credential": "host.deny()",
        "credential-v1": "host.deny()",
    }
    for name, body in credentials.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.215.0"}
        manifest["requires"].append("world-authentication-v1" if name == "credential-v1" else "world-authentication-v10")
        declaration = copy.deepcopy(behaviors["world.authentication"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"accounts": declaration}
        manifest["replacements"] = {"org.hackerelite.base:world.authentication": "accounts"}
        login = 'host.credential(n,k,5,300)' if name == "login-credential" else "host.deny()"
        source = "return {password=function(c) host.deny();return nil end,cypher=function(u) host.deny();return nil end,connection=function() return 'allowed' end, credential=function(a,n,r,k) " + body + "; return nil end, authenticate=function(a,n,c,r,k) " + login + "; return nil end, permits=function() return true end}"
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve() if "--rule-pack" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.password-breaker"
    with tempfile.TemporaryDirectory(prefix="hacker élite cracking ") as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / "reference.json", references())
        result = subprocess.run([str(contract), str(data), str(base), str(root), str(example)],
                                cwd=root, capture_output=True, encoding="utf-8", timeout=150, check=False)
        assert "private-cracking-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
