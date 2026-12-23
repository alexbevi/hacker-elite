# SPDX-License-Identifier: GPL-3.0-or-later
"""Player construction facts, retained history and gateway-load normalization."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def case(**changes):
    return {"new": True, "id": None, "proximity": None, "value": None, "progress": None, "source": 15000, **changes}


def oracle(test, custom=False):
    if test.get("cancelled"):
        return dict(error=True, reads=0)
    value = {key: test[key] for key in ("id", "proximity", "value", "progress")}
    read = test["source"] is not None and (custom or test["new"] and test["value"] is None)
    if read and (test.get("source_error") or test.get("cancel_source")):
        return dict(error=True, reads=1)
    if custom:
        value.update(id=401, proximity=-9, value=test["source"] if read else 999, progress=[-3, -4, 65536])
    elif test["new"]:
        value.update(id=test["id"] if test["id"] is not None else 0,
                     proximity=test["proximity"] if test["proximity"] is not None else 0,
                     progress=test["progress"] if test["progress"] is not None else [0, 0, 0])
        if read: value["value"] = test["source"]
    elif value["value"] is not None and value["value"] < 0:
        value["value"] = 0
    return value | dict(reads=int(read))


def invoke(binary, data, base, root, cases, pack=None):
    write_json(root/"cases.json", cases)
    command = [str(binary), str(data), str(base), str(root)]
    if pack: command.append(str(pack))
    result = subprocess.run(command, text=True, capture_output=True, timeout=100)
    assert result.returncode == 0 and result.stderr == "", result.stderr
    return json.loads(result.stdout)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    cases = [case(**dict(zip(("id", "proximity", "value", "progress"), values)), **{"new": new, "source": source})
             for values in itertools.product((None, 0), (None, 0), (None, 0), (None, [0, 0, 0]))
             for new in (False, True) for source in (None, 17)]
    for value in (-(2**31), -1, 0, 1, 2**31-1):
        cases += [case(**{"new": new, "id": value, "proximity": value, "value": value,
                          "progress": [value, value, value], "source": value}) for new in (False, True)]
    cases += [case(**{"new": new, "terminal": True}) for new in (False, True)]
    cases += [case(source=None), case(source_error=True), case(**{"new": False, "source_error": True}),
              case(cancelled=True, failure=4), case(cancel_source=True, failure=4)]
    with tempfile.TemporaryDirectory(prefix="he player runtime ") as folder:
        root = Path(folder)
        for test, actual in zip(cases, invoke(binary, data, base, root, cases), strict=True):
            assert actual == oracle(test), (test, actual, oracle(test))
        model = json.loads((base/"manifest.json").read_text())
        custom = '''local calls=0
        return {prepare=function(new)
          calls=calls+1;if calls~=1 then error("retained VM") end
          host.set("instance_id",401);host.set("proximity",-9);host.progress(-3,-4,65536)
          host.set("definition_value",host.definition_available() and host.definition_value() or 999)
          return nil
        end}'''
        native = behavior_script(base, "world.player-runtime").read_text()
        scripts = {
            "custom": custom,
            "empty": 'return {prepare=function() return nil end}',
            "module-error": 'error("private-player-runtime-error")',
            "module-host": 'host.known("progress")\n'+native,
            "late-error": custom.replace('return nil', 'error("private-player-runtime-error");return nil'),
            "duplicate-set": custom.replace('return nil', 'host.set("proximity",0);return nil'),
            "duplicate-progress": custom.replace('return nil', 'host.progress(0,0,0);return nil'),
            "unknown-set": custom.replace('"instance_id",401', '"unknown",401'),
            "wrong-set-type": custom.replace('"instance_id",401', '"instance_id","401"'),
            "large-set": custom.replace('"instance_id",401', '"instance_id",2147483648'),
            "small-set": custom.replace('"instance_id",401', '"instance_id",-2147483649'),
            "large-progress": custom.replace('host.progress(-3,-4,65536)', 'host.progress(0,2147483648,0)'),
            "small-progress": custom.replace('host.progress(-3,-4,65536)', 'host.progress(0,0,-2147483649)'),
            "wrong-return": custom.replace('return nil', 'return 1'),
            "unknown-read": 'return {prepare=function() host.known("unknown") end}',
            "missing-read": 'return {prepare=function() host.value("instance_id") end}',
            "no-source": 'return {prepare=function() host.definition_value() end}',
            "no-rng": 'return {prepare=function() host.random(0,1) end}',
            "no-ui": 'return {prepare=function() host.screen() end}',
            "budget": 'return {prepare=function() while true do end end}',
            "host-budget": 'return {prepare=function() for i=1,1000 do host.known("progress") end end}',
            "heap-budget": 'return {prepare=function() local x=string.rep("x",2097152) end}',
            "cached-source": '''return {prepare=function()
              if host.definition_key()~="Gateway ALPHA       " then error("key") end
              local a=host.definition_value();if a~=host.definition_value() then error("changed") end
              host.set("definition_value",a);return nil end}''',
            "captured-reads": '''return {prepare=function()
              host.set("instance_id",9);if host.known("instance_id") then error("staged read") end
              host.progress(1,2,3);if host.known("progress") then error("staged read") end
              return nil end}''',
        }
        for name in ("signature", "schema", "extra-export", "missing-feature"):
            scripts[name] = native
        for name, script in scripts.items():
            pack = root/name
            manifest = gameplay_pack(pack)
            manifest.update(id="org.example.player-runtime", dependencies={"org.hackerelite.base": model["version"]})
            manifest["requires"].append("player-runtime-v1")
            declaration = copy.deepcopy(model["behaviors"]["world.player-runtime"])
            declaration["script"] = "scripts/flow.lua"
            if name == "signature": declaration["exports"]["prepare"]["result"] = "integer"
            elif name == "schema": declaration["state_schema"] = 1
            elif name == "extra-export": declaration["exports"]["other"] = dict(function="other", arguments=[], result="nil")
            elif name == "missing-feature": manifest["requires"].remove("player-runtime-v1")
            manifest["behaviors"] = {"runtime": declaration}
            manifest["replacements"] = {"org.hackerelite.base:world.player-runtime": "runtime"}
            write_json(pack/"manifest.json", manifest)
            (pack/"scripts/flow.lua").write_text(script)
            if name in ("signature", "extra-export"):
                result = subprocess.run([str(binary), str(data), str(base), str(root), str(pack)], text=True, capture_output=True, timeout=30)
                assert result.returncode != 0 and result.stdout == "" and "incompatible public contract" in result.stderr, (name, result)
                continue
            chosen = cases if name == "custom" else [case(source=None if name == "no-source" else 17)]
            if name in ("budget", "host-budget", "heap-budget"):
                chosen[0]["failure"] = {"budget": 1, "host-budget": 3, "heap-budget": 2}[name]
            actual = invoke(binary, data, base, root, chosen, pack)
            if name == "custom": expected = [oracle(test, custom=True) for test in chosen]
            elif name == "empty": expected = [{key: chosen[0][key] for key in ("id", "proximity", "value", "progress")} | dict(reads=0)]
            elif name == "cached-source": expected = [dict(id=None, proximity=None, value=17, progress=None, reads=1)]
            elif name == "captured-reads": expected = [dict(id=9, proximity=None, value=None, progress=[1,2,3], reads=0)]
            else: expected = [dict(error=True, reads=int(name in ("late-error", "duplicate-set", "duplicate-progress", "wrong-return")))]
            assert actual == expected, (name, actual, expected)
        print(f"{len(cases)} default/custom vectors and {len(scripts)} provider policies passed")
