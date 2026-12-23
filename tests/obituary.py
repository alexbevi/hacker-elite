# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent retail obituary arithmetic and selected-provider failure checks."""
import copy
import json
from pathlib import Path
import random
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

ERROR = {"error": True}
FIELDS = ("balance", "uplink", "neuromancer", "special_missions", "lives_ruined", "systems_destroyed",
          "high_security_hacks", "uplink_score", "gateway_value")


def case(**changes):
    return dict.fromkeys(FIELDS, 0) | dict(handle="Captured previous handle é", date=123, demo=False, warez=False) | changes


def signed(value):
    value %= 2**32
    return value if value < 2**31 else value-2**32


def quotient(value, divisor):
    return (-1 if value < 0 else 1) * (abs(value)//divisor)


def oracle(test, custom=False):
    if (not test["date"] or not test["handle"] or len(test["handle"].encode()) > 127 or "\0" in test["handle"] or
            any(test.get(key) for key in ("cancelled", "bad_reason", "bad_utf8"))):
        return ERROR
    result = {key: test[key] for key in FIELDS[:7]}
    result["money"] = result.pop("balance")
    if custom:
        result["money"], result["uplink"], result["neuromancer"], result["special_missions"] = -17, -18, -19, -20
        result["lives_ruined"], result["systems_destroyed"], result["high_security_hacks"], result["score"] = -21, -22, -23, 765
    else:
        result["money"] = min(result["money"], 10000000)
        score = test["uplink_score"]
        for value in (test["lives_ruined"], test["systems_destroyed"], test["high_security_hacks"],
                      quotient(result["money"], 100), quotient(test["gateway_value"], 1000),
                      (test["special_missions"] & 0xffff).bit_count()*200):
            score = signed(score+value)
        result["score"] = 0 if test["warez"] else signed(score*100)
    return result


def invoke(binary, data, base, root, cases, replacement=None):
    write_json(root/"cases.json", cases)
    args = [str(binary), str(data), str(base), str(root)]
    if replacement: args.append(str(replacement))
    result = subprocess.run(args, capture_output=True, text=True, timeout=100)
    assert result.returncode == 0 and result.stderr == "", result.stderr
    return json.loads(result.stdout)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    cases = [case(demo=demo, warez=warez) for demo in (False, True) for warez in (False, True)]
    values = [-(2**31), -10000001, -1001, -1000, -999, -101, -100, -99, -1, 0, 1, 99, 100, 101,
              999, 1000, 1001, 9999999, 10000000, 10000001, 2**31-1]
    cases += [case(**{key: value}) for key in FIELDS for value in values]
    cases += [case(special_missions=1 << bit) for bit in range(31)]
    cases += [case(special_missions=mask) for mask in (0xffff, 0x10000, 0x1ffff, 0x5555, 0xaaaa, -1, -65536)]
    rng = random.Random(0x805c430)
    cases += [case(**{key: rng.randrange(-(2**31), 2**31) for key in FIELDS}, demo=bool(i&1), warez=bool(i&2)) for i in range(64)]
    cases += [case(date=0), case(handle=""), case(handle="é"*64), case(handle="bad\0name"), case(bad_utf8=True),
              case(bad_reason=True), case(cancelled=True, failure=4)]
    with tempfile.TemporaryDirectory(prefix="he obituary ") as folder:
        root = Path(folder)
        for test, actual in zip(cases, invoke(binary, data, base, root, cases), strict=True):
            assert actual == oracle(test), (test, actual, oracle(test))
        model = json.loads((base/"manifest.json").read_text())
        native = behavior_script(base, "world.obituary").read_text()
        custom = '''local calls=0
        return {evaluate=function()
          calls=calls+1;if calls~=1 then error("retained VM") end
          host.capture(-17,-18,-19,-20,-21,-22,-23,765);return nil
        end}'''
        scripts = {
            "custom": custom,
            "module-error": 'error("private-obituary-error")',
            "module-host": 'host.fact("balance")\n'+native,
            "missing-capture": 'return {evaluate=function() return nil end}',
            "duplicate-capture": custom.replace(';return nil', ';host.capture(0,0,0,0,0,0,0,0);return nil'),
            "late-error": custom.replace(';return nil', ';error("private-obituary-error");return nil'),
            "wrong-return": custom.replace('return nil', 'return 1'),
            "unknown-fact": native.replace('"balance"', '"unknown"'),
            "no-rng": custom.replace('765', 'host.random(1,2)'),
            "no-ui": custom.replace('765', 'host.screen()'),
            "budget": 'return {evaluate=function() while true do end end}',
            "host-budget": 'return {evaluate=function() for i=1,1000 do host.fact("balance") end end}',
            "heap-budget": 'return {evaluate=function() local x=string.rep("x", 2097152) end}',
        }
        for index in range(8):
            args = ['0']*8
            for label, value in (("large", "2147483648"), ("small", "-2147483649"), ("type", '"0"')):
                args[index] = value
                scripts[f"{label}-{index}"] = 'return {evaluate=function() host.capture('+','.join(args)+');return nil end}'
        for name in ("signature", "schema", "extra-export", "missing-feature"):
            scripts[name] = native
        for name, source in scripts.items():
            pack = root/name
            manifest = gameplay_pack(pack)
            manifest.update(id="org.example.obituary", dependencies={"org.hackerelite.base": model["version"]})
            manifest["requires"].append("obituary-v1")
            declaration = copy.deepcopy(model["behaviors"]["world.obituary"])
            declaration["script"] = "scripts/flow.lua"
            if name == "signature": declaration["exports"]["evaluate"]["result"] = "integer"
            elif name == "schema": declaration["state_schema"] = 1
            elif name == "extra-export": declaration["exports"]["other"] = dict(function="other", arguments=[], result="nil")
            elif name == "missing-feature": manifest["requires"].remove("obituary-v1")
            manifest["behaviors"] = {"obituary": declaration}
            manifest["replacements"] = {"org.hackerelite.base:world.obituary": "obituary"}
            write_json(pack/"manifest.json", manifest)
            (pack/"scripts/flow.lua").write_text(source)
            if name in ("signature", "extra-export"):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(pack)], capture_output=True, text=True, timeout=30)
                assert result.returncode != 0 and result.stdout == "" and "incompatible public contract" in result.stderr, (name, result)
                continue
            chosen = cases if name == "custom" else [case(**({"failure": {"budget": 1, "host-budget": 3, "heap-budget": 2}[name]} if name in ("budget", "host-budget", "heap-budget") else {}))]
            actual = invoke(binary, data, base, root, chosen, pack)
            expected = [oracle(test, custom=True) for test in chosen] if name == "custom" else [ERROR]
            assert actual == expected, (name, actual, expected)
        print(f"{len(cases)} default/custom vectors and {len(scripts)} provider policies passed")
