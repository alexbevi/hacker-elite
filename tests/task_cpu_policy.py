# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected CPU policy versus exact rational rounding and independent replacements."""
import copy
from fractions import Fraction
import json
import math
from pathlib import Path
import random
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from extended_float import double_bits, rounded, vectors
from gameplay_pack_fixture import gameplay_pack


def e(value):
    return rounded(Fraction(value), 64)


def d(value):
    return float(rounded(value, 53, -1022))


def allocation(priorities, event, index):
    p = priorities.copy()

    def change(i, delta, redistribute=False):
        total = e(Fraction(p[i]) + Fraction(delta))
        if total > 1:
            actual, p[i] = d(e(1 - Fraction(p[i]))), 1.0
        elif total < 0:
            actual, p[i] = d(e(-Fraction(p[i]))), 0.0
        else:
            actual, p[i] = delta, d(total)
        if redistribute:
            for other in range(len(p)):
                if other != i:
                    product = e(Fraction(actual) * Fraction(p[other]))
                    ratio = e(Fraction(len(p), len(p) - 1))
                    change(other, d(e(-ratio * product)))

    if event == "add":
        p.append(0.0)
        share = d(e(Fraction(1, len(p))))
        for i in range(len(p) - 1):
            change(i, d(e(-Fraction(share) * Fraction(p[i]))))
        change(len(p) - 1, share)
    elif event == "remove":
        removed = p.pop(index)
        if p:
            ratio = d(e(Fraction(len(p) + 1, len(p))))
            for i in range(len(p)):
                change(i, d(e(e(Fraction(removed) * Fraction(p[i])) * Fraction(ratio))))
    else:
        change(index, 0.2 if event == "increase" else -0.2, True)
    if p:
        total = 0.0
        for value in p:
            total = d(e(Fraction(total) + Fraction(value)))
        deficit = d(e(1 - Fraction(total)))
        if deficit > 0.05:
            for i in range(len(p)):
                change(i, d(e(Fraction(deficit) * Fraction(p[i]))))
    return [double_bits(value) for value in p]


def reference():
    rng = random.Random(0x817B150)
    cases = []
    inputs = [[], [1.0], [0.0], [0.7, 0.3], [0.0, 0.95], [0.0, math.nextafter(0.95, 1.0)],
              [1.0, 1.0], [0.0, 0.0], [math.nextafter(1.0, 0.0), 2.0 ** -53]]
    inputs += [[rng.random() for _ in range(rng.randint(1, 16))] for _ in range(100)]
    for p in inputs:
        for event in ["add"] + (["remove", "increase", "decrease"] if p else []):
            index = rng.randrange(len(p)) if p else 0
            if p == [0.0, 0.95] or p == [0.0, math.nextafter(0.95, 1.0)]:
                index = 0
            cases.append({"priorities": [double_bits(x) for x in p], "event": event, "index": index,
                          "expected": allocation(p, event, index)})
    p = [0.7, float.fromhex("0x1.405f71b3d83bfp-2")] + [0.0] * 8
    cases.append({"priorities": [double_bits(x) for x in p], "event": "increase", "index": 0,
                  "expected": allocation(p, "increase", 0)})
    return {"allocations": cases, "cycles": vectors()["cycles"]}


def fixtures(root, base):
    declaration = json.loads((base / "manifest.json").read_text())["behaviors"]["tasks.cpu-policy"]
    good_allocate = "for i=1,count do host.publish_priority(i,host.priority(i)) end"
    good_work = "host.publish_work(accumulator,0,accumulator)"
    bodies = {
        "partial": 'host.publish_priority(1,0.5); error("cpu fault")',
        "missing": "",
        "duplicate": "host.publish_priority(1,0.5); host.publish_priority(1,0.5)",
        "index": "host.publish_priority(count+1,0.5)",
        "negative": "host.publish_priority(1,-0.1)",
        "large": "host.publish_priority(1,1.1)",
        "integer": "host.publish_priority(1,0)",
        "nan": "host.publish_priority(1,0.0/0.0)",
        "wrong-result": good_allocate + "; return 1",
        "no-return": good_allocate,
        "wrong-phase": "host.publish_work(0.0,0,0.0)",
        "invalid-handle": "host.ext_store(999)",
        "wrong-handle-type": "host.ext_store(1.0)",
        "integer-range": "host.ext_integer(2147483648)",
        "arithmetic": "local x=host.ext_integer(0);host.ext_div(x,x)",
        "arena": "for i=1,16385 do host.ext_integer(i) end",
        "host-budget": "for i=1,100 do host.ext_integer(i) end",
        "instructions": "while true do end",
    }
    work_bodies = {
        "work-partial": 'host.publish_work(1.0,1,0.0); error("cpu fault")',
        "work-missing": "",
        "work-duplicate": good_work + ";" + good_work,
        "work-negative": "host.publish_work(-1.0,1,0.0)",
        "work-large": "host.publish_work(0.0,2147483648,0.0)",
        "work-fraction": "host.publish_work(0.0,1.0,0.0)",
        "work-phase": "host.priority(1)",
        "work-remainder": "host.publish_work(1.0,0,0.0)",
        "stale": "host.ext_store(saved)",
    }
    cycle_bodies = {
        "cycle-missing": "",
        "cycle-budget": "host.publish_cycle(false,1)",
        "cycle-range": "host.publish_cycle(true,-1)",
        "cycle-large": "host.publish_cycle(true,2147483648)",
        "cycle-duplicate": "host.publish_cycle(false,0);host.publish_cycle(false,0)",
        "cycle-phase": "host.publish_work(0.0,0,0.0)",
        "cycle-result": "host.publish_cycle(false,0);return 1",
    }
    variants = {name: (body, good_work) for name, body in bodies.items()}
    variants.update({name: (good_allocate, body) for name, body in work_bodies.items()})
    variants.update({name: (good_allocate, good_work) for name in cycle_bodies})
    variants.update({name: (good_allocate, good_work) for name in ["module", "module-host", "feature", "signature", "schema", "requires"]})
    for name, (allocate, work) in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["dependencies"] = {"org.hackerelite.base": "0.206.0"}
        if name != "feature":
            manifest["requires"].append("task-cpu-policy-v1")
        if name == "requires":
            manifest["requires"].remove("behaviors-v1")
        behavior = copy.deepcopy(declaration)
        behavior["script"] = "scripts/flow.lua"
        if name == "signature":
            behavior["exports"]["work"]["result"] = "integer"
        if name == "schema":
            behavior["state_schema"] = 1
        if name == "host-budget":
            behavior["limits"]["host_calls"] = 8
        if name == "stale":
            allocate = "saved=host.ext_integer(17);" + allocate
        manifest["behaviors"] = {"cpu": behavior}
        manifest["replacements"] = {"org.hackerelite.base:tasks.cpu-policy": "cpu"}
        if name not in ["wrong-result", "no-return"]:
            allocate += "; return nil"
        cycle = cycle_bodies.get(name, "host.publish_cycle(false,0)")
        if name != "cycle-result":
            cycle += ";return nil"
        script = ("local saved; return {allocate=function(event,count,index,removed) " + allocate +
                  " end,work=function(budget,priority,accumulator) " + work + "; return nil end," +
                  "cycle=function(cpu_speed,elapsed,game_speed) " + cycle + " end}")
        if name == "module":
            script = 'error("cpu module")'
        if name == "module-host":
            script = "host.ext_integer(1);" + script
        write_json(folder / "manifest.json", manifest)
        (folder / "scripts/flow.lua").write_text(script, encoding="utf-8")
    folder = root / "translation"
    entries = {"hud.cpu.title": message("Localized CPU")}
    manifest, _ = translation_fixture(folder, "org.example.cpu-translation", "org.hackerelite.base", "en", entries, list(entries))
    manifest["dependencies"]["org.hackerelite.base"] = "0.206.0"
    write_json(folder / "manifest.json", manifest)
    write_json(root / "reference.json", reference())


if __name__ == "__main__":
    contract, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    example = Path(sys.argv[sys.argv.index("--rule-pack") + 1]).resolve() if "--rule-pack" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.cpu-policy"
    with tempfile.TemporaryDirectory(prefix="hacker élite CPU policy ") as directory:
        fixtures(Path(directory), base)
        outcome = subprocess.run([str(contract), str(data), str(base), directory, str(example)],
                                 cwd=directory, capture_output=True, encoding="utf-8", timeout=100, check=False)
        print(outcome.stdout, end="")
        if outcome.returncode:
            raise RuntimeError(outcome.stderr)
