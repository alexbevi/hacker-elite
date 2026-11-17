# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent native log lookup/recovery vectors and selected-rule boundaries."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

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
    scripts.update({name: scripts["custom"] for name in ("signature", "missing-export", "extra-export", "schema", "missing-feature")})
    for name, source in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        manifest["requires"].append("log-trace-v1")
        declaration = copy.deepcopy(model["behaviors"]["world.log-trace"])
        declaration["script"] = "scripts/flow.lua"
        if name == "signature":
            declaration["exports"]["step"]["arguments"] = ["string"]
        elif name == "missing-export":
            declaration["exports"] = {}
        elif name == "extra-export":
            declaration["exports"]["other"] = dict(function="other", arguments=[], result="nil")
        elif name == "schema":
            declaration["state_schema"] = "private-state"
        elif name == "missing-feature":
            manifest["requires"].remove("log-trace-v1")
        manifest["behaviors"] = {"trace": declaration}
        manifest["replacements"] = {"org.hackerelite.base:world.log-trace": "trace"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(source)


if __name__ == "__main__":
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    cases = vectors()
    expected = [oracle(test) for test in cases]
    with tempfile.TemporaryDirectory(prefix="he log trace ") as directory:
        root = Path(directory); write_json(root / "vectors.json", cases); providers(root, base)
        outputs = []
        for flags in ([], ["--logging"]):
            result = subprocess.run([str(binary), str(data), str(base), str(root), *flags], capture_output=True, text=True, timeout=120)
            assert result.returncode == 0, result.stderr
            assert all(value not in result.stderr for value in ("private-trace-owner", "private-trace-data2", "private-trace-data3", "private-trace-payload"))
            assert "[tracing]" not in result.stderr, "A prepared lookup emitted a committed outcome"
            actual = json.loads(result.stdout)
            assert len(actual) == len(expected)
            for index, (observed, wanted) in enumerate(zip(actual, expected)):
                assert observed == wanted, f"Native lookup mismatch at vector {index}"
            outputs.append(result.stdout)
        assert outputs[0] == outputs[1], "Tracing changed lookup/recovery candidates"
    print(f"{len(cases)} native log lookup/recovery vectors, bounded chains and custom-provider failures passed")
