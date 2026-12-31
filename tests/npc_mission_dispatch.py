# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent investigator preorder, board eligibility and native draw expectations."""
from fractions import Fraction as F
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from mission_generation import binary32

NOW = 1300000


def person(name, rating=7, targetable=True, status=0):
    return dict(name=name, rating=rating, targetable=targetable, status=status)


def offer(identity, difficulty=7, minimum=7, kind=6, hacker="PLAYER", priority=False, date=NOW - 604801):
    return dict(id=identity, date=date, type=kind, difficulty=difficulty, minimum=minimum,
                hacker=hacker if kind == 6 else "", priority=priority)


def preorder(people):
    nodes, root = [], None
    for i, value in enumerate(people):
        nodes.append([i, None, None])
        if root is None:
            root = i
            continue
        current = root
        while True:
            side = 1 if value["name"].encode() <= people[current]["name"].encode() else 2
            if nodes[current][side] is None:
                nodes[current][side] = i
                break
            current = nodes[current][side]
    result, pending = [], [root] if root is not None else []
    while pending:
        current = pending.pop()
        result.append(current)
        for side in [2, 1]:
            if nodes[current][side] is not None:
                pending.append(nodes[current][side])
    return result


def expected(case, coverage):
    seed = case["seed"]

    def raw_draw():
        nonlocal seed
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
        return (seed * 0xdeadbf03) & 0x7fffffff

    def native_index(bound):
        return int(F(raw_draw() * bound, 2**31))

    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            last = total + F(raw_draw(), 2**31)
            total = binary32(last)
        return max(mean - variation, min(mean + variation, mean + F(variation, 3) * (last - 6)))

    if not case["people"]:
        return {"error": "agent"}
    eligible = []
    for i in preorder(case["people"]):
        value = case["people"][i]
        if value["targetable"] and value["rating"] > 0:
            if value["status"] is None:
                return {"error": "agent"}
            if value["status"] == 0:
                eligible.append(i)
    chosen = eligible[native_index(len(eligible))] if eligible else -1
    result = {"person": chosen, "selected_seed": seed, "mission": 0, "attempt": 0, "seed": seed}
    if chosen == -1:
        coverage.add("needs-agent")
        return result
    actor = case["people"][chosen]
    older = []
    for value in case["offers"]:
        if value["minimum"] > actor["rating"] or value["type"] == 0 or (
                value["type"] == 6 and value["hacker"] == actor["name"]):
            continue
        if value["priority"]:
            coverage.add("priority")
            mission, hours = value, native_index(2) + 1
            break
        if value["date"] + 604800 < case["now"]:
            older.append(value)
    else:
        older.sort(key=lambda o: o["difficulty"])
        if not older:
            coverage.add("no-offer")
            return result
        raw = int(normal(len(older) // 4, len(older) // 2))
        coverage.add("negative-index" if raw < 0 else "positive-index" if raw > 0 else "zero-index")
        mission, hours = older[max(0, raw)], native_index(4) + 1
    date = case["notified"] + hours * 3600
    if date > 0xffffffff:
        return {"error": "mission"}
    result.update(mission=mission["id"], attempt=date, seed=seed)
    return result


def vectors():
    result = []

    def add(people, offers, seeds=(1, 3, 26, 31, 110, 322, 12345, 24680, 0xffffffff), now=NOW, notified=NOW - 10):
        result.extend(dict(people=people, offers=offers, seed=seed, now=now, notified=notified) for seed in seeds)

    people = [person("Middle", 9), person("Zulu", 14), person("Alpha", 7), person("Bravo", 0),
              person("Hidden", 20, False, None), person("Inactive", 14, status=1), person("Negative", 9, status=-1)]
    add(people, [])
    # Samples one below the first native slot boundary, at draws 1, 2 and 14.
    add([person("Actor"), person("Other")], [], seeds=[0xe8925665])
    add([person("Actor")], [offer(1, priority=True)], seeds=[0x192f8ef1])
    add([person("Actor")], [offer(1)], seeds=[0x6a2e5d6f])
    for size in [1, 2, 3, 4, 5, 8, 15, 31, 64, 127, 256]:
        add(people, [offer(i + 1, difficulty=(size - i) % 13, minimum=i % 17) for i in range(size)])
    for boundary in [-1, 0, 1]:
        add([person("Actor", 14)], [offer(1, date=NOW - 604800 + boundary)])
    add([person("Actor", 14)], [offer(1, priority=True, date=NOW + 1)])
    add([person("Actor", 14)], [offer(1), offer(2, priority=True), offer(3, priority=True)])
    add([person("Actor", 14)], [offer(1, minimum=15, priority=True), offer(2, kind=0, priority=True),
         offer(3, hacker="Actor", priority=True), offer(4, hacker="actor", priority=True)])
    add([person("Actor", 14)], [offer(1, kind=1, priority=True), offer(2, priority=True)])
    add([person("Actor", 14)], [offer(i + 1, difficulty=7) for i in range(256)])
    add([person("Actor", 14)], [offer(i + 1, minimum=0) for i in range(8)], seeds=[12])
    for size in [2, 8, 64, 256]:
        add([person("Actor", 14)], [offer(i + 1, difficulty=i, kind=4) for i in range(size)])
        add([person("Actor", 14)], [offer(i + 1, difficulty=size - i, kind=3) for i in range(size)])
    add([person("Zulu", 7), person("Alpha", 7), person("Middle", 7)], [offer(1)])
    add([person("Below zero", -1, status=None), person("Eligible", 7)], [offer(1)])
    add([person("Below zero", -(2**31), status=None)], [offer(1)])
    for status in [None, 0, 1, -1, 0x7fffffff]:
        add([person("Actor", status=status)], [offer(1)])
        add([person("Actor", rating=0, status=status)], [offer(1)])
    add([], [offer(1)])
    for ordered in [False, True]:
        cohort = [person(f"Person {i:03}", i % 15, i % 7 != 0, i % 3) for i in range(513)]
        if not ordered:
            cohort = cohort[128:] + list(reversed(cohort[:128]))
        add(cohort, [offer(1, priority=True)])
    add([person("Actor", 14)], [offer(1, priority=True)], notified=0xffffffff - 3000, now=0xffffffff)
    return result


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    source = '''return {
      choose_agent=function()return 0 end,
      choose_mission=function(now,notified,name,rating)host.random(5,5);host.assign(host.offer_count()-1);host.attempt(notified+17);return nil end,
      next_deadline=function(date,initial)return date+17 end
    }'''
    scripts = {
        "custom": source,
        "signed-rank": source.replace("return 0 end", "assert(host.person_rating(0)==-2147483648);return 1 end"),
        "fresh": '''local count=0;return {
          choose_agent=function()count=count+1;return count-1 end,
          choose_mission=function(now,notified)count=count+1;host.assign(0);host.attempt(notified+count);return nil end,
          next_deadline=function(date)count=count+1;return date+count end}''',
        "module": "host.person_count();" + source,
        "agent-index": source.replace("return 0 end", "return 256 end"),
        "agent-return": source.replace("return 0 end", 'return "0" end'),
        "agent-host": source.replace("return 0 end", "host.offer_count();return 0 end"),
        "agent-status": source.replace("return 0 end", "host.person_status(0);return 0 end"),
        "agent-late": source.replace("return 0 end", 'host.random(0,99);error("npc-dispatch-private-marker") end'),
        "agent-budget": source.replace("return 0 end", "while true do end end"),
        "mission-index": source.replace("host.offer_count()-1", "256"),
        "mission-date": source.replace("notified+17", "4294967296"),
        "mission-duplicate": source.replace("return nil end", "host.assign(0);host.attempt(notified+1);return nil end"),
        "mission-missing-attempt": source.replace("host.attempt(notified+17);", ""),
        "mission-early-attempt": source.replace("host.assign(host.offer_count()-1)", "host.attempt(notified+17);host.assign(host.offer_count()-1)"),
        "mission-double-attempt": source.replace("return nil end", "host.attempt(notified+17);return nil end"),
        "mission-return": source.replace("return nil end", "return true end"),
        "mission-host": source.replace("host.random(5,5)", "host.person_count()"),
        "mission-late": source.replace("return nil end", 'error("npc-dispatch-private-marker") end'),
        "mission-budget": source.replace("return nil end", "while true do end end"),
        "cadence-host": source.replace("return date+17", "host.random(0,99);return date+17"),
        "cadence-equal": source.replace("return date+17", "return date"),
        "cadence-overflow": source.replace("return date+17", "return 4294967296"),
    }
    scripts.update({k: source for k in ["feature", "retired-v2", "schema", "signature", "extra-export", "init-signature"]})
    initialize = 'initialize=function(count)host.set_player_status(0);for i=0,count-1 do host.set_person_status(i,0) end;return nil end,'
    initializers = {
        "init-custom": 'host.set_player_status(-2147483648);for i=0,count-1 do assert(host.person_name(i)~= "");host.set_person_status(i,host.person_targetable(i) and -host.person_id(i) or host.person_id(i)) end;return nil',
        "init-fresh": 'counter=counter+1;host.set_player_status(counter);for i=0,count-1 do host.set_person_status(i,counter) end;return nil',
        "init-no-player": 'for i=0,count-1 do host.set_person_status(i,0) end;return nil',
        "init-no-person": 'host.set_player_status(0);return nil',
        "init-duplicate": 'host.set_player_status(0);host.set_player_status(0);return nil',
        "init-duplicate-person": 'host.set_player_status(0);host.set_person_status(0,0);host.set_person_status(0,0);return nil',
        "init-index": 'host.set_player_status(0);host.set_person_status(count,0);return nil',
        "init-overflow": 'host.set_player_status(2147483648);return nil',
        "init-fraction": 'host.set_player_status(0.5);return nil',
        "init-host": 'host.random(0,99);return nil',
        "init-phase": 'host.person_status(0);return nil',
        "init-late": 'host.set_player_status(0);host.set_person_status(0,0);error("npc-dispatch-private-marker")',
        "init-budget": 'while true do end',
        "init-return": 'host.set_player_status(0);for i=0,count-1 do host.set_person_status(i,0) end;return true',
    }
    scripts.update({key: source for key in initializers})
    for key, script in scripts.items():
        init = initialize if key not in initializers else 'initialize=function(count)' + initializers[key] + ' end,'
        script = script.replace('return {', 'return {' + init, 1)
        if key == "init-fresh": script = 'local counter=0;' + script
        folder = root / key
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.npc-dispatch"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        if key == "retired-v2":
            manifest["requires"].append("npc-mission-dispatch-v2")
        elif key != "feature":
            manifest["requires"].append("npc-mission-dispatch-v3")
        declaration = copy.deepcopy(model["behaviors"]["missions.npc-dispatch"])
        declaration["script"] = "scripts/flow.lua"
        if key == "schema":
            declaration["state_schema"] = 1
        if key == "signature":
            declaration["exports"]["choose_agent"]["arguments"] = ["integer"]
        if key == "init-signature":
            declaration["exports"]["initialize"]["arguments"] = []
        if key == "extra-export":
            declaration["exports"]["extra"] = declaration["exports"]["choose_agent"]
        manifest["behaviors"] = {"rule": declaration}
        manifest["replacements"] = {"hacker-elite:missions.npc-dispatch": "rule"}
        if key == "init-custom":
            # The opening fixture exercises NPC initialization without mission births.
            manifest["requires"].append("mission-generation-v16")
            generation = copy.deepcopy(model["behaviors"]["missions.generate"])
            generation["script"] = "scripts/generation.lua"
            manifest["behaviors"]["generation"] = generation
            manifest["replacements"]["hacker-elite:missions.generate"] = "generation"
            original = behavior_script(base, "missions.generate").read_text()
            (folder / "scripts/generation.lua").write_text('local m=(function() ' + original + ' end)();m.initialize=function()return nil end;return m')
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script)

    for key, script in {
        "seed-off": "return {seed_allowed=function(known,count) assert(known and count == 2); return false end}",
        "seed-guard": "return {seed_allowed=function() error('Saved dispatch evaluated seed eligibility') end}",
    }.items():
        folder = root / key
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        target = "missions.npc-dispatch-opening"
        manifest["behaviors"] = {"opening": dict(model["behaviors"][target], script="scripts/flow.lua")}
        manifest["replacements"] = {f"hacker-elite:{target}": "opening"}
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite NPC dispatch ") as folder:
        root = Path(folder)
        fixtures(root, base)
        cases = vectors()
        write_json(root / "vectors.json", cases)
        coverage = set()
        expected_values = [expected(case, coverage) for case in cases]
        prior = None
        for logging in [False, True]:
            command = [str(binary), str(data), str(base), str(root)] + (["--logging"] if logging else [])
            result = subprocess.run(command, capture_output=True, text=True, timeout=150)
            assert result.returncode == 0, result.stderr
            assert result.stderr == "", "Private dispatch preparation emitted a committed diagnostic"
            values = json.loads(result.stdout)
            for i, (actual, wanted) in enumerate(zip(values, expected_values, strict=True)):
                assert actual == wanted, (i, cases[i], actual, wanted)
            if prior is not None:
                assert values == prior, "Logging changed selection/RNG"
            prior = values
        inspection = subprocess.run([str(binary), str(data), str(base), str(root), "--inspect"],
                                    capture_output=True, text=True, timeout=60)
        assert inspection.returncode == 0, inspection.stderr
        assert inspection.stdout == inspection.stderr == ""
        assert {"needs-agent", "no-offer", "priority", "negative-index", "positive-index", "zero-index"} <= coverage, coverage
        print(f"{len(cases)} independent NPC dispatch vectors; replacement, budget, isolation and logging checks passed")
