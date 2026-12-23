# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent native log lookup/recovery vectors and selected-rule boundaries."""
import copy
import itertools
import json
import random
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

SOURCE, TARGET = "192.0.2.1", "192.0.2.3"


def log(kind=5, date=100, source=SOURCE, next_host=TARGET):
    return dict(date=date, source=source, owner="private-trace-owner", type=kind,
                suspicious=1, data=[next_host, "private-trace-data2", None])


def pair(value):
    return [copy.deepcopy(value), copy.deepcopy(value)]


def case(bank, skill=9, kind=2, company=0, date=100, computers=None):
    return dict(bank=bank, destination=TARGET, date=date, skill=skill, type=kind,
                company=company, computers=[SOURCE] if computers is None else computers)


def oracle(test):
    logs = copy.deepcopy(test["bank"])
    recovered, rejected = [], []
    for index, entry in enumerate(logs):
        visible, original = entry
        if visible is None:
            continue
        recovery = None
        if visible["type"] == -1:
            if test["skill"] > 6 and original is not None:
                recovery = 0
        elif test["skill"] > 8 and original is not None:
            if any(visible[key] != original[key] for key in ("type", "suspicious", "source", "owner", "date")):
                recovery = 1
        if recovery is not None:
            recovered.append([index, recovery, visible != original])
            visible = entry[0] = copy.deepcopy(original)
        if not test["date"] - 10 < visible["date"] < test["date"] + 10:
            continue
        if visible["type"] not in (4, 5) or visible["data"][0] != test["destination"]:
            continue
        if visible["type"] == 4:
            return dict(bank=logs, outcome=0, slot=index, next="", recoveries=recovered, rejected=rejected)
        if visible["source"] not in test["computers"]:
            rejected.append([index, 0])
        elif test["type"] == 8 and test["skill"] <= 5:
            rejected.append([index, 1])
        elif test["company"] == 6 and test["skill"] <= 7:
            rejected.append([index, 2])
        else:
            return dict(bank=logs, outcome=1, slot=index, next=visible["source"], recoveries=recovered, rejected=rejected)
    return dict(bank=logs, outcome=2 if test["type"] == 16 else 3, slot=-1, next="", recoveries=recovered, rejected=rejected)


def vectors():
    result = []
    for skill, kind, company, relative in itertools.product((5, 6, 7, 8, 9), (2, 8, 16), (0, 6), (-11, -10, -9, 0, 9, 10, 11)):
        result.append(case([pair(log(date=100 + relative))], skill, kind, company))
    for skill, field in itertools.product((6, 7, 8, 9), ("type", "suspicious", "source", "owner", "date", "data1", "data2", "data3")):
        original = log()
        visible = copy.deepcopy(original)
        if field.startswith("data"):
            visible["data"][int(field[-1]) - 1] = "changed-private-data"
        else:
            visible[field] = dict(type=1, suspicious=0, source="192.0.2.9", owner="altered", date=105)[field]
        result.append(case([[visible, original]], skill))
    marker = log(kind=-1, source="Unknown", next_host=None)
    for skill in (6, 7, 8, 9):
        result.extend([case([[marker, log()]], skill), case([[marker, log(date=1)]], skill),
                       case([[None, log()], [None, None]], skill), case([[marker, marker]], skill)])
    for kind, missing in itertools.product((2, 8, 16), (None, "", "other-host")):
        result.append(case([pair(log(next_host=missing))], 9, kind))
    result.extend([
        case([pair(log(source="missing")), pair(log())]),
        case([pair(log(kind=4))], 0, 8, 6),
        case([pair(log()), pair(log(kind=4))], 5, 8),
        case([pair(log()), pair(log(kind=4))], 7, 2, 6),
        case([pair(log(source="missing")), pair(log(kind=4))], 0, 8, 6),
        case([pair(log(date=109)), pair(log(date=91))]),
        case([pair(log(date=1))], date=1),
        case([pair(log(date=0xffffffff))], date=0xffffffff),
        case([], 9, 16), case([], 9, 2),
    ])
    # The last compared native property differs, so every slot restores before
    # scanning continues past its unresolved source. Data-only changes stay ignored.
    dense = []
    for _ in range(4096):
        original = log(source="missing")
        visible = copy.deepcopy(original); visible["date"] = 101
        dense.append([visible, original])
    result.append(case(dense))
    return result


def trace_world(world, source, destination, date, skill):
    computers = {c["address"]: c for c in world["computers"]}
    companies = {c["name"]: c["type"] for c in world["companies"]}
    visited, steps, endpoint = set(), [], ""
    while True:
        key = (source, destination)
        if key in visited:
            stop = 6; break
        visited.add(key)
        if len(steps) == 256:
            stop = 7; break
        if source not in computers:
            stop = 3; break
        c = computers[source]
        if c["company"] not in companies:
            stop = 4; break
        if c["bank"] is None:
            stop = 5; break
        result = oracle(dict(bank=c["bank"], skill=skill, destination=destination, date=date,
                             type=c["type"], company=companies[c["company"]], computers=list(computers)))
        c["bank"] = result.pop("bank")
        steps.append(dict(bank=source, destination=destination, **result))
        if result["outcome"] == 1:
            destination, source = source, result["next"]
            continue
        stop = {0: 0, 2: 1, 3: 2}[result["outcome"]]
        if stop in (0, 1):
            endpoint = source
        break
    return dict(stop=stop, endpoint=endpoint, stopped_at=source, steps=steps)


def preorder(people):
    left, right = {}, {}
    for index in range(1, len(people)):
        node = 0
        while True:
            edge = left if people[index]["name"].encode() <= people[node]["name"].encode() else right
            if node not in edge:
                edge[node] = index; break
            node = edge[node]
    stack, result = [0], []
    while stack:
        node = stack.pop(); result.append(node)
        if node in right: stack.append(right[node])
        if node in left: stack.append(left[node])
    return result


def attempt_oracle(test):
    world = copy.deepcopy(test["world"])
    people, suspect = test["people"], test["suspect"]
    target = next((c for c in world["computers"] if c["address"] == test["target"]), None)
    result = dict(stop=1, person=-1, slot=-1, banks=[], observations=[])
    if target is None:
        result["stop"] = 2; return result
    if target["bank"] is None:
        result["stop"] = 3; return result
    for slot in range(len(target["bank"])):
        visible, original = target["bank"][slot]
        if visible is None: continue
        recovery = None
        if visible["type"] == -1:
            if test["skill"] > 6: recovery = 0
        elif test["skill"] > 8 and any(visible[k] != original[k] for k in ("type", "suspicious", "source", "owner", "date")):
            recovery = 1
        if recovery is not None:
            result["observations"].append(dict(kind="recovery", slot=slot, recovery=recovery, changed=visible != original))
            target["bank"][slot][0] = visible = copy.deepcopy(original)
        if visible["suspicious"] == 0 or visible["owner"] != people[suspect]["name"]: continue
        result["observations"].append(dict(kind="clear", slot=slot, visible_changed=visible["suspicious"] != 0,
                                           original_changed=original["suspicious"] != 0))
        visible["suspicious"] = original["suspicious"] = 0
        if visible["type"] != 2: continue
        lookup = trace_world(world, visible["source"], test["target"], visible["date"], test["skill"])
        result["observations"].append(dict(kind="lookup", slot=slot, **lookup))
        endpoint = lookup["endpoint"]
        if not endpoint: continue
        who = suspect if people[suspect]["host"] == endpoint else next((i for i in preorder(people) if people[i]["host"] == endpoint), None)
        if who is not None:
            result.update(stop=0, person=who, slot=slot); break
        result["observations"].append(dict(kind="unattributed", slot=slot))
    for before, after in zip(test["world"]["computers"], world["computers"]):
        if before["bank"] != after["bank"]:
            result["banks"].append(dict(address=after["address"], bank=after["bank"]))
    return result


def attempt_case(entries, skill=9, people=None, source_logs=None, source_type=16):
    return dict(world=dict(companies=[dict(name="Example", type=0)], computers=[
        dict(address=TARGET, type=2, company="Example", bank=copy.deepcopy(entries)),
        dict(address=SOURCE, type=source_type, company="Example", bank=copy.deepcopy(source_logs or [])),
    ]), people=people or [dict(name="private-trace-owner", host=SOURCE)], suspect=0, target=TARGET, skill=skill)


def attempt_vectors():
    cases = []
    for skill, kind, suspicion, matching in itertools.product((6, 7, 8, 9), (1, 2), (0, 1, 2, 3, -1), (False, True)):
        entry = log(kind=kind); entry["suspicious"] = suspicion
        if not matching: entry["owner"] = "another-private-owner"
        cases.append(attempt_case([pair(entry)], skill))
    original = log(kind=2)
    marker = log(kind=-1); marker.update(source="Unknown", owner=" ", suspicious=0)
    for skill in (6, 7, 8, 9):
        cases.extend([attempt_case([[marker, original]], skill),
                      attempt_case([[None, original], pair(original)], skill)])
        for field in ("type", "suspicious", "source", "owner", "date", "data1"):
            changed = copy.deepcopy(original)
            if field == "data1": changed["data"][0] = "altered-private-data"
            else: changed[field] = dict(type=1, suspicious=0, source="missing", owner="another", date=999)[field]
            cases.append(attempt_case([[changed, original]], skill))
    people = [dict(name="private-trace-owner", host="elsewhere"), dict(name="Zed", host=SOURCE), dict(name="Alice", host=SOURCE)]
    cases.append(attempt_case([pair(original)], people=people))  # Tree preorder picks Zed before Alice despite alphabetic order.
    expected = attempt_case([pair(original)], people=[dict(name="Z", host=SOURCE), dict(name="private-trace-owner", host=SOURCE)])
    expected["suspect"] = 1; cases.append(expected)  # Expected suspect wins before tree scan.
    people = [dict(name="M", host="elsewhere"), dict(name="Z", host=SOURCE), dict(name="A", host="other"), dict(name="B", host=SOURCE)]
    cases.append(attempt_case([pair(dict(original, owner="M"))], people=people))
    cases.append(attempt_case([pair(original)], people=[dict(name="private-trace-owner", host="elsewhere")]))
    missing = dict(original, source="missing")
    blank = dict(original, source="")
    cases.extend([attempt_case([pair(missing), pair(original)]), attempt_case([pair(blank), pair(original)]),
                  attempt_case([pair(original)], source_type=2), attempt_case([pair(original)], source_type=8),
                  attempt_case([pair(original)], source_logs=[pair(log(kind=4))], source_type=2)])
    # A chain's original recovery remains after no person matches; the outer scan
    # continues to another target entry rather than retrying a parent bank.
    branch = attempt_case([pair(original), pair(dict(original, source="192.0.2.9"))], people=[dict(name="private-trace-owner", host="192.0.2.9")],
                          source_logs=[[marker, log(kind=4)]], source_type=2)
    branch["world"]["computers"].append(dict(address="192.0.2.9", type=16, company="Example", bank=[])); cases.append(branch)
    # Lookup can re-enter the target and restore a later target slot before the
    # outer scan reaches it. Retain the child edits and exact observation order.
    returning = attempt_case([pair(original), [marker, dict(original, type=1)]], source_logs=[pair(log(source=TARGET))], source_type=2)
    cases.append(returning)
    for missing_kind in ("computer", "bank", "company"):
        c = attempt_case([pair(original)])
        if missing_kind == "computer": c["world"]["computers"].pop()
        elif missing_kind == "bank": c["world"]["computers"][1]["bank"] = None
        else: c["world"]["computers"][1]["company"] = "Absent"
        cases.append(c)
    unknown_target = attempt_case([]); unknown_target["world"]["computers"].pop(0); cases.append(unknown_target)
    unknown_bank = attempt_case([]); unknown_bank["world"]["computers"][0]["bank"] = None; cases.append(unknown_bank)
    cases.append(attempt_case([]))
    cases.append(attempt_case([pair(original), [marker, dict(original, owner="irrelevant")]]))
    dense = []
    for _ in range(4096):
        old = log(kind=1); new = dict(old, date=101); dense.append([new, old])
    cases.append(attempt_case(dense))
    cases.append(attempt_case([[dict(log(kind=2, source="missing"), date=101), log(kind=2, source="missing")] for _ in range(4096)]))
    cases.append(attempt_case([[log(kind=1), dict(log(kind=1), suspicious=0)]], skill=8))
    cases.append(attempt_case([pair(log(kind=-1))], skill=7))
    cases.append(attempt_case([pair(log(kind=2, date=200))], source_type=2, source_logs=[pair(log(kind=4, date=200))]))
    # Maximum captured people, a degenerate name tree, unrelated recoveries and
    # one unattributed endpoint exercise the declared VM budget together.
    crowd = [dict(name=f"person{i:03}", host="unrelated") for i in range(513)]
    many = copy.deepcopy(dense); many[-1] = pair(dict(original, owner="person000"))
    cases.append(attempt_case(many, people=crowd))
    rng = random.Random(194)
    for mode in range(12):
        names = ["x" * 50 + f"{i:04}" for i in range(513)]
        if mode == 1: names.reverse()
        elif mode > 1: rng.shuffle(names)
        crowd = [dict(name=name, host=SOURCE if i in (126, 255, 512) else "unrelated") for i, name in enumerate(names)]
        crowd[0]["name"] = "private-trace-owner"
        cases.append(attempt_case([pair(original)], people=crowd))
    return cases


def providers(root, base):
    model = json.loads((base / "manifest.json").read_text())
    scripts = {
        "custom": 'local count=0; return {step=function() count=count+1; if count~=1 then error("retained VM") end; host.publish("gateway",-1);return nil end}',
        "load-host": 'host.next_visible(-1);return {step=function() return nil end}',
        "missing-result": 'return {step=function() return nil end}',
        "invalid-slot": 'return {step=function() host.integer(4096,"type");return nil end}',
        "invalid-field": 'return {step=function() host.equal_original(0,"password");return nil end}',
        "after-publish": 'return {step=function() host.publish("missing",-1);host.next_visible(-1);return nil end}',
        "duplicate-publish": 'return {step=function() host.publish("missing",-1);host.publish("gateway",-1);return nil end}',
        "duplicate-restore": 'return {step=function() host.restore(0,"marker");host.restore(0,"modified");return nil end}',
        "duplicate-reject": 'return {step=function() host.reject(0,"source-unavailable");host.reject(0,"computer-skill");return nil end}',
        "bad-source": 'return {step=function() host.publish("follow",0);return nil end}',
        "late-error": 'return {step=function() host.restore(0,"modified");error("private-trace-payload") end}',
        "chain-error": 'return {step=function(destination) if destination=="192.0.2.3" then host.restore(0,"marker");host.publish("follow",0);return nil end;error("private-trace-payload") end}',
        "instructions": 'return {step=function() while true do end end}',
    }
    attempt_scripts = {
        "custom-attempt": 'host.clear_suspicion(0);host.lookup(0);host.publish("attributed",0,1);return nil',
        "attempt-after-publish": 'host.publish("exhausted",-1,-1);host.next_visible(-1);return nil',
        "attempt-double-clear": 'host.clear_suspicion(0);host.clear_suspicion(0);return nil',
        "attempt-double-lookup": 'host.lookup(0);host.lookup(0);return nil',
        "attempt-bad-person": 'host.publish("attributed",0,257);return nil',
        "attempt-missing-result": 'return nil',
        "attempt-late-error": 'host.clear_suspicion(0);host.lookup(0);error("private-trace-payload")',
        "attempt-chain-error": 'host.clear_suspicion(0);host.lookup(0);host.publish("exhausted",-1,-1);return nil',
        "attempt-step-host": 'host.has_source(0);return nil',
        "attempt-bad-slot": 'host.clear_suspicion(-1);return nil',
        "attempt-bad-kind": 'host.publish("missing",-1,-1);return nil',
        "attempt-long-name": 'host.publish("attributed",0,1);return nil',
        "attempt-unattributed-before-lookup": 'host.unattributed(0);return nil',
        "attempt-double-unattributed": 'host.lookup(0);host.unattributed(0);host.unattributed(0);return nil',
        "attempt-instructions": 'while true do end',
    }
    for name, body in attempt_scripts.items():
        step = 'host.publish("gateway",-1);return nil'
        if name == "attempt-late-error": step = 'host.restore(0,"marker");host.publish("gateway",-1);return nil'
        if name == "attempt-chain-error": step = 'error("private-trace-payload")'
        count = 'count=count+1;if count~=1 then error("retained VM") end;'
        scripts[name] = 'local count=0;return {attempt=function() '+count+body+' end,step=function() '+count+step+' end}'
    scripts["step-attempt-host"] = 'return {step=function() host.person_count();return nil end}'
    scripts["attempt-load-host"] = 'host.person_count();return {attempt=function() return nil end,step=function() return nil end}'
    scripts.update({name: scripts["custom"] for name in ("signature", "attempt-signature", "attribute-signature", "missing-attribute", "missing-attempt", "missing-export", "extra-export", "schema", "missing-feature", "old-feature")})
    native = behavior_script(base, "world.log-trace").read_text()
    attribute_scripts = {
        "attribute-custom": 'return 1',
        "attribute-last": 'return host.person_count()-1',
        "attribute-missing": 'return -1',
        "attribute-bad-person": 'return 257',
        "attribute-bad-result": 'return "1"',
        "attribute-step-host": 'host.next_visible(-1);return -1',
        "attribute-late-error": 'host.person_host(0);error("private-trace-payload")',
        "attribute-instructions": 'while true do end',
    }
    for name, body in attribute_scripts.items():
        custom = 'function() count=count+1;if count~=1 then error("retained VM") end;'+body+' end'
        scripts[name] = 'local count=0;'+native.replace('attribute=attribute}', 'attribute='+custom+'}')
    for name, source in scripts.items():
        if name not in attribute_scripts:
            source = source.replace('return {step=', 'return {attempt=function() host.publish("exhausted",-1,-1);return nil end,step=', 1)
            source = source.replace('return {', 'return {attribute=function() return -1 end,', 1)
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        manifest["requires"].append("log-trace-v2")
        declaration = copy.deepcopy(model["behaviors"]["world.log-trace"])
        declaration["script"] = "scripts/flow.lua"
        if name == "attribute-signature":
            declaration["exports"]["attribute"]["result"] = "string"
        elif name == "missing-attribute":
            declaration["exports"].pop("attribute")
        elif name == "attempt-signature":
            declaration["exports"]["attempt"]["arguments"] = ["integer"]
        elif name == "missing-attempt":
            declaration["exports"].pop("attempt")
        elif name == "old-feature":
            manifest["requires"][manifest["requires"].index("log-trace-v2")] = "log-trace-v1"
        elif name == "signature":
            declaration["exports"]["step"]["arguments"] = ["string"]
        elif name == "missing-export":
            declaration["exports"] = {}
        elif name == "extra-export":
            declaration["exports"]["other"] = dict(function="other", arguments=[], result="nil")
        elif name == "schema":
            declaration["state_schema"] = "private-state"
        elif name == "missing-feature":
            manifest["requires"].remove("log-trace-v2")
        manifest["behaviors"] = {"trace": declaration}
        manifest["replacements"] = {"org.hackerelite.base:world.log-trace": "trace"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    cases = vectors()
    attempts = attempt_vectors()
    expected = [oracle(test) for test in cases]
    expected_attempts = [attempt_oracle(test) for test in attempts]
    with tempfile.TemporaryDirectory(prefix="he log trace ") as directory:
        root = Path(directory); write_json(root / "vectors.json", cases); write_json(root / "attempts.json", attempts); providers(root, base)
        outputs = []
        for flags in ([], ["--logging"]):
            result = subprocess.run([str(binary), str(data), str(base), str(root), *flags], capture_output=True, text=True, timeout=120)
            assert result.returncode == 0, result.stderr
            assert all(value not in result.stderr for value in ("private-trace-owner", "private-trace-data2", "private-trace-data3", "private-trace-payload"))
            assert not any(line.startswith("[tracing ") for line in result.stderr.splitlines()), \
                "A prepared lookup emitted a committed outcome"
            actual = json.loads(result.stdout)
            assert len(actual["attempts"]) == len(expected_attempts)
            for index, (observed, wanted) in enumerate(zip(actual["attempts"], expected_attempts)):
                assert observed == wanted, f"Native attempt mismatch at vector {index}"
            assert len(actual["steps"]) == len(expected)
            for index, (observed, wanted) in enumerate(zip(actual["steps"], expected)):
                assert observed == wanted, f"Native lookup mismatch at vector {index}"
            outputs.append(result.stdout)
        assert outputs[0] == outputs[1], "Tracing changed lookup/recovery candidates"
    print(f"{len(cases)} lookup and {len(attempts)} target-attempt vectors, bounded chains and custom-provider failures passed")
