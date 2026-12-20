# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent ComputerHacked admission, factory, credential and RNG expectations."""
from fractions import Fraction as F
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from mission_generation import Random, binary32
from financial_mission_generation import RANKS

RANKS = ["Uber-Skilled" if rank == "Uber-skilled" else rank for rank in RANKS]

WORDS = ["amber", "birch", "cedar", "dawn", "ember"]
TARGET = "10.20.30.41"
PREFIX = "org.hackerelite.base:missions.trace."


def recipe(key, arguments=None, references=None):
    return {"behavior": "org.hackerelite.base:missions.generate", "key": key,
            "arguments": {k: {"type": "integer" if isinstance(v, int) else "string", "value": v}
                          for k, v in (arguments or {}).items()}, "references": references or {}}


def expected(case, before, coverage):
    random = Random(before["seed"])
    draw = random.draw

    def scaled_draw(bound):
        return int(F(draw(0, 0x7fffffff) * bound, 2**31))

    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            last = total + F(draw(0, 0x7fffffff), 2**31)
            total = binary32(last)
        return max(mean - variation, min(mean + variation, mean + F(variation, 3) * (last - 6)))

    def wrap(value):
        return (value + 2**31) % 2**32 - 2**31

    completed = case.get("completed", False)
    recent = before["recent"] if completed else [wrap(before["recent"][0] + 1), wrap(before["recent"][1] + 1), before["recent"][2]]
    result = {"outcome": 1, "mission": 0, "reported": not completed, "seed": random.state, "recent": recent,
              "next": before["next"], "pending": copy.deepcopy(before["pending"]),
              "records": [], "offer": None, "text": None, "reads": 0}
    if not completed and case["action"] < 8:
        coverage.add("action-before-actor")
        return result
    hacker = case.get("hacker", "PLAYER")
    if hacker not in ["PLAYER", "NPC Owner", "Agent"]:
        return {"error": True}
    if hacker != "PLAYER":
        chance = scaled_draw(100)
        coverage.add(f"chance-{chance}")
        if chance > 29:
            result.update(outcome=2, seed=random.state)
            return result
    if not completed and any(o["type"] == 6 and o["hacker"] == hacker and o["first"] == TARGET for o in before["pending"]):
        coverage.add("duplicate-after-chance")
        result.update(outcome=3, seed=random.state)
        return result
    if completed and case.get("missing_link"):
        return {"error": True}
    difficulty = int(normal(7, 2))
    if difficulty < 7:
        coverage.add("difficulty-clamp")
        payment = int(normal(12600, 3780))
        difficulty = 7
    else:
        coverage.add(f"difficulty-{difficulty}")
        payment = int(normal(difficulty * 1800, binary32(F(difficulty * 1800) * F(0.3))))
    acceptance = min(10, difficulty + scaled_draw(3))
    payment = int(F(payment, 100)) * 100
    username = password = None
    if case["type"] == 2:
        if case.get("empty_words") or case.get("nul_words"):
            return {"error": True}
        capacity = 100 * ((len(WORDS) + 99) // 100)
        slot = scaled_draw(capacity)
        while slot >= len(WORDS):
            coverage.add("vacant-password-slot")
            slot = scaled_draw(capacity)
        password = WORDS[slot]
        letters = [chr(97 + scaled_draw(26)) for _ in range(4)]
        username = "temp" + "".join(reversed(letters))
        if username in before["account_names"] or before["record_count"] == 4096 or before["account_count"] == 256:
            return {"error": True}
    if len(hacker.encode()) > 63 or len(before["pending"]) == 256:
        return {"error": True}
    date, mission = before["date"], before["next"]
    fields = {"year": date // 31104000 + 1970, "month": date // 2592000 % 12 + 1,
              "day": date // 86400 % 30 + 1, "hour": date // 3600 % 24, "minute": date // 60 % 60}
    contact = "internal@Fixture Company.net"
    details = {"contact": contact, "location": "Fixture Internal", "address": TARGET}
    if username:
        details.update(username=username, password=password)
    rank = recipe("org.hackerelite.base:desktop.status.rating.uplink." + RANKS[acceptance].lower().replace("-", "_"))
    public = recipe(PREFIX + "public", {"payment": payment, "difficulty": difficulty}, {"rank": rank})
    m = {"id": mission, "type": 6, "difficulty": difficulty, "payment": payment, "payment_status": 0,
         "employer": recipe("org.hackerelite.base:world.company.name", {"company": "Fixture Company"}),
         "contact": contact, "description": recipe(PREFIX + "description"),
         "details": recipe(PREFIX + ("details.credentials" if username else "details"), details,
                           {"incident_date": recipe("org.hackerelite.base:calendar.short", fields)}),
         "target": TARGET, "data": "", "display_file": "", "links": [TARGET], "trace_hacker": hacker,
         "trace_receiver": "",
         "contact_terms": {"maximum_payment": int(F(payment) * F(1.1)), "money_reason": recipe(PREFIX + "money_reason"),
                           "target_information": recipe(PREFIX + "target"), "security_information": recipe(PREFIX + "security")}}
    if hacker == "PLAYER":
        m["npc_priority"] = True
    if username:
        m["codes"] = [{"address": TARGET, "value": f"NAME:'{username}', CODE:'{password}'"}]
        result["records"] = [{"id": before["record_next"], "fields": {"Name": username, "Password": password, "Security": "3"}}]
        result["reads"] = 1
    pending = {"id": mission, "date": date, "type": 6, "hacker": hacker, "first": TARGET}
    position = next((i for i, o in enumerate(result["pending"]) if o["date"] < date), len(result["pending"]))
    result["pending"].insert(position, pending)
    when = f'{fields["hour"]:02}:{fields["minute"]:02}, {fields["day"]}-{fields["month"]}-{fields["year"]}'
    text = ("Our computer systems were recently compromised by a computer hacker.\nFind this hacker and send his name to us.  We will deal with him in our own way.\n\n"
            f"The compromised system is :\nFixture Internal\nIP : {TARGET}\n\nThe hack occured around {when}.\n")
    if username:
        text += f"We have provided you with level 3 clearence to our system.\nYour username is {username}\nAnd your password is {password}\n\n"
    text += f"Once completed, send the name of the hacker to {contact} and payment will be delivered.\nEND"
    result.update(outcome=0, mission=mission, seed=random.state, next=mission + 1,
                  offer={"mission": m, "date": date, "public_details": public, "minimum_rating": min(10, difficulty), "accept_rating": acceptance},
                  text={"description": "Trace a hacker who recently broke into our systems", "employer": "Fixture Company", "details": text,
                        "public": f"Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\nAn UplinkRating of {RANKS[acceptance]} or above will be sufficient for automatic acceptance.\n\n"})
    return result


def run(binary, data, base, root, logging=False):
    command = [str(binary), str(data), str(base), str(root)] + (["--logging"] if logging else [])
    value = subprocess.run(command, capture_output=True, text=True, timeout=180)
    assert value.returncode == 0, value.stderr
    for private in ["admission-private-key", "ordinary-private-key", "NPC Owner", "NAME:'", "CODE:'"]:
        assert private not in value.stderr, (private, value.stderr)
    assert "Investigation admission committed" not in value.stderr
    return json.loads(value.stdout), value.stderr


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite trace admission ") as folder:
        root = Path(folder)
        (root / "words.txt").write_text("amber birch\tcedar\r\ndawn\vember\n")
        cases = [{"seed": seed, "type": kind, "action": action, "hacker": hacker}
                 for seed in [1, 3, 8, 12345, 24680, 0xffffffff]
                 for kind in [0, 2, 8, 16] for action in [7, 8, 9, 16] for hacker in ["PLAYER", "NPC Owner"]]
        for seed in [26, 322]:
            cases.append({"seed": seed, "type": 2, "action": 9})
        for seed in [9, 86]:
            for duplicate in [False, True]:
                cases.append({"seed": seed, "type": 2, "action": 9, "hacker": "NPC Owner", "duplicate": duplicate,
                              "verify_saved_admission": seed == 9 and not duplicate})
        cases.append({"seed": 12345, "type": 2, "action": 9, "collision": "tempazxe"})
        for flag in ["duplicate", "assigned", "wrap", "full_records", "full_accounts", "full_board", "empty_words", "nul_words"]:
            cases.append({"seed": 12345, "type": 2, "action": 9, flag: True})
        for flag in ["old", "other_target", "other_hacker"]:
            cases.append({"seed": 12345, "type": 2, "action": 9, "duplicate": True, flag: True})
        for hacker in ["Agent", "missing", "x" * 64]:
            for action in [0, 8]:
                cases.append({"seed": 3, "type": 2, "action": action, "hacker": hacker, "long_actor": hacker.startswith("x")})
        cases += [{"seed": seed, "type": kind, "action": 0, "hacker": hacker, "completed": True, "duplicate": duplicate}
                  for seed in [1, 9, 86, 12345] for kind in [0, 2]
                  for hacker in ["PLAYER", "NPC Owner"] for duplicate in [False, True]]
        cases += [{"seed": seed, "type": 2, "action": 0, "hacker": "NPC Owner", "completed": True, "missing_link": True}
                  for seed in [9,86]]
        coverage = set()
        write_json(root / "cases.json", cases)
        values, quiet = run(binary, data, base, root)
        assert quiet == "", quiet
        for i, (case, vector) in enumerate(zip(cases, values, strict=True)):
            want = expected(case, vector["before"], coverage)
            if case.get("collision"):
                assert want.get("error"), (case, want)
            if case.get("verify_saved_admission"):
                offer = want["offer"]
                assert (offer["minimum_rating"], offer["accept_rating"], offer["mission"]["payment"]) == (7, 9, 13300)
            assert vector["actual"] == want, (i, case, vector["actual"], want)
        logged, _ = run(binary, data, base, root, True)
        assert logged == values, "Tracing diagnostics changed admission results"
        assert {"difficulty-clamp", "difficulty-7", "difficulty-8", "difficulty-9", "chance-29", "chance-30",
                "duplicate-after-chance", "action-before-actor", "vacant-password-slot"} <= coverage, coverage
        print(f"{len(cases)} independent trace admission vectors and logging equality passed")
