# SPDX-License-Identifier: GPL-3.0-or-later
"""Native seizure deadlines, unconditional warnings and captured-ID outcomes."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

ERROR = {"error": True, "active": False}
VALUES = [-(2**31), -1, 0, 1, 2**31-1]


def case(**changes):
    return {"now": 100, "player": True, "captured": 0, "current": 1, "proximity": 0, **changes}


def oracle(test, custom=False):
    if test.get("cancelled"):
        return dict(schedule=ERROR, warning=ERROR, resolve=ERROR)
    now = test["now"]
    if not now:
        schedule = {"error": True, "active": True}
    else:
        values = [("warning", now+30), ("seizure", now+60)] if custom else [("seizure", now+10800), ("warning", now+10680)]
        schedule = ERROR if any(date > 2**32-1 for _, date in values) else [dict(kind=kind, date=date) for kind, date in values]
    warning = -7 if custom and test["proximity"] < 0 else 17 if custom else 2
    if not test["player"]:
        resolved = dict(kind=0, uplink=0, neuro=0)
    elif custom:
        resolved = dict(kind=1, uplink=4, neuro=-9)
    elif test["current"] is None:
        resolved = ERROR
    elif test["captured"] == test["current"]:
        resolved = dict(kind=2, uplink=0, neuro=0)
    else:
        resolved = dict(kind=1, uplink=-30, neuro=150)
    return dict(schedule=schedule, warning=warning, resolve=resolved)


def invoke(binary, data, base, root, cases, replacement=None):
    write_json(root / "cases.json", cases)
    args = [str(binary), str(data), str(base), str(root)]
    if replacement:
        args.append(str(replacement))
    result = subprocess.run(args, capture_output=True, text=True, timeout=100)
    assert result.returncode == 0, result.stderr
    assert result.stderr == "", result.stderr
    return json.loads(result.stdout)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    cases = [case(player=player, captured=captured, current=current, proximity=proximity)
             for player, captured, current, proximity in itertools.product((False, True), VALUES, [None, *VALUES], VALUES)]
    cases += [case(now=now) for now in (0, 1, 2**32-1-10800, 2**32-10800, 2**32-1)]
    cases += [case(cancelled=True)]
    with tempfile.TemporaryDirectory(prefix="he gateway seizure ") as folder:
        root = Path(folder)
        for test, actual in zip(cases, invoke(binary, data, base, root, cases), strict=True):
            assert actual == oracle(test), (test, actual, oracle(test))
        model = json.loads((base / "manifest.json").read_text())
        native = (base / "scripts/gateway_seizure.lua").read_text()
        custom = '''local calls=0
        local function once() calls=calls+1;if calls~=1 then error("retained VM") end end
        return {
          schedule=function(now) once();host.schedule("warning",now+30);host.schedule("seizure",now+60);return nil end,
          warning=function(proximity) once();return proximity<0 and -7 or 17 end,
          resolve=function() once();if host.is_player() then host.outcome("escape",4,-9) else host.outcome("none",0,0) end;return nil end}
        '''
        scripts = {
            "custom": custom,
            "module-error": 'error("private-seizure-error")',
            "module-host": 'host.current_id_known()\n'+native,
            "late-schedule": native.replace('host.schedule("warning", now + 178 * 60)', 'error("private-seizure-error")'),
            "duplicate-schedule": native.replace('now + 178 * 60', 'now + 180 * 60').replace('"warning", now', '"seizure", now'),
            "invalid-event": native.replace('"warning", now', '"unknown", now'),
            "invalid-date": native.replace('now + 180 * 60', '0'),
            "schedule-read": native.replace('now + 180 * 60', 'host.current_id()'),
            "invalid-warning": native.replace('return 2', 'return 2147483648'),
            "wrong-warning-type": native.replace('return 2', 'return "2"'),
            "warning-write": native.replace('return 2', 'host.outcome("none",0,0);return 2'),
            "missing-outcome": native.replace('host.outcome("escape", -30, 150)', 'local ignored=1'),
            "duplicate-outcome": native.replace('host.outcome("escape", -30, 150)', 'host.outcome("escape", -30, 150);host.outcome("none",0,0)'),
            "invalid-outcome": native.replace('"escape", -30, 150', '"unknown", -30, 150'),
            "invalid-score": native.replace('"escape", -30, 150', '"escape", -2147483649, 150'),
            "none-with-score": native.replace('"escape", -30, 150', '"none", -30, 150'),
            "npc-terminal": native.replace('"none", 0, 0', '"disavow", 0, 0'),
            "late-outcome": native.replace('host.outcome("escape", -30, 150)', 'host.outcome("escape", -30, 150);error("private-seizure-error")'),
            "resolve-write": native.replace('host.outcome("escape", -30, 150)', 'host.schedule("warning",1)'),
            "no-rng": native.replace('return 2', 'return host.random(0,1)'),
            "budget": native.replace('return 2', 'while true do end'),
            "empty-schedule": native.replace('host.schedule("seizure", now + 180 * 60)', '').replace('host.schedule("warning", now + 178 * 60)', ''),
        }
        for name in ("signature", "schema", "missing-export", "extra-export", "missing-feature"):
            scripts[name] = native
        for name, source in scripts.items():
            pack = root / name
            manifest = gameplay_pack(pack)
            manifest.update(id="org.example.seizure", dependencies={"org.hackerelite.base": model["version"]})
            manifest["requires"].append("gateway-seizure-v1")
            declaration = copy.deepcopy(model["behaviors"]["world.gateway-seizure"])
            declaration["script"] = "scripts/flow.lua"
            if name == "signature": declaration["exports"]["warning"]["result"] = "string"
            elif name == "schema": declaration["state_schema"] = 1
            elif name == "missing-export": declaration["exports"].pop("warning")
            elif name == "extra-export": declaration["exports"]["other"] = dict(function="other", arguments=[], result="nil")
            elif name == "missing-feature": manifest["requires"].remove("gateway-seizure-v1")
            manifest["behaviors"] = {"seizure": declaration}
            manifest["replacements"] = {"org.hackerelite.base:world.gateway-seizure": "seizure"}
            write_json(pack / "manifest.json", manifest)
            (pack / "scripts/flow.lua").write_text(source)
            if name in ("signature", "missing-export", "extra-export"):
                invalid = subprocess.run([str(binary), str(data), str(base), str(root), str(pack)], capture_output=True, text=True, timeout=30)
                assert invalid.returncode != 0 and invalid.stdout == "", (name, invalid)
                assert "incompatible public contract" in invalid.stderr, (name, invalid.stderr)
                continue
            chosen = cases if name == "custom" else [case(), case(player=False)]
            for test, actual in zip(chosen, invoke(binary, data, base, root, chosen, pack), strict=True):
                want = oracle(test, custom=name == "custom")
                if name == "custom":
                    pass
                elif name in ("module-error", "module-host", "signature", "schema", "missing-export", "extra-export", "missing-feature"):
                    want = dict(schedule=ERROR, warning=ERROR, resolve=ERROR)
                elif name in ("late-schedule", "duplicate-schedule", "invalid-event", "invalid-date", "schedule-read"):
                    want["schedule"] = ERROR
                elif name in ("invalid-warning", "wrong-warning-type", "warning-write", "no-rng", "budget"):
                    want["warning"] = ERROR
                elif name == "npc-terminal":
                    if not test["player"]: want["resolve"] = ERROR
                elif name == "empty-schedule":
                    want["schedule"] = []
                else:
                    if test["player"]: want["resolve"] = ERROR
                assert actual == want, (name, test, actual, want)
        print(f"{len(cases)} default/custom vectors and {len(scripts)} provider policies passed")
