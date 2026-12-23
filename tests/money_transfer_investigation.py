# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent money-transfer admission, extended arithmetic, captures and rollback."""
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
from trace_admission import recipe, RANKS

PREFIX = "org.hackerelite.base:missions.trace.transfer."


def expected(case, before, coverage, custom=False):
    seed = before["random_state"]
    def draw(low, high):
        nonlocal seed
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
        return low + ((seed * 0xDEADBF03) & 0xffffffff) % (high - low + 1)
    def scaled(bound):
        return draw(0, 0x7fffffff) * bound // (1 << 31)
    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            last = total + F(draw(0, 0x7fffffff), 1 << 31)
            total = binary32(last)
        return max(mean - variation, min(mean + variation, mean + F(variation, 3) * (last - 6)))
    player = case.get("player", True)
    if case.get("cancelled") or (case.get("unknown_hacker") and not player):
        return {"error": True}
    hacker = "PLAYER" if player else before["population"]["people"][0]["name"]
    if not player:
        chance = scaled(100)
        coverage.add(f"chance-{chance}")
        if chance >= 30:
            return {"outcome": 2, "seed": seed, "next": before["mission_board"]["next_mission_id"], "offer": None, "text": None}
    if any(case.get(key) for key in ("missing", "missing_destination", "unknown_world", "long_receiver", "full", "exhausted")):
        return {"error": True}
    if case.get("long_hacker") and not player:
        return {"error": True}
    raw = int(normal(8, 2))
    coverage.add("clamp" if raw < 8 else f"difficulty-{raw}")
    difficulty = max(raw, 8)
    payment = int(normal(difficulty * 1800, binary32(F(difficulty * 1800) * F(0.3))))
    acceptance = min(10, difficulty + scaled(3))
    payment = int(F(payment, 100)) * 100 + (123 if custom else 0)
    backdate = before["date"] - scaled(96) * 3600 - scaled(60) * 60
    date = backdate if case.get("initial") else before["date"]
    current = case.get("current")
    address = before["account"]["bank"] if current else "10.20.30.41"
    location = "Current customer bank" if current else "Fixture Internal"
    account = before["account"]["number"] if current else 50
    password = "investigation-private-key" if current else "private-bank-password-50"
    receiver = "Agent" if case.get("cross") else before["population"]["people"][0 if case.get("same") else 1]["name"]
    contact = "internal@Fixture Company.net"
    fields = {"year": before["date"] // 31104000 + 1970, "month": before["date"] // 2592000 % 12 + 1,
              "day": before["date"] // 86400 % 30 + 1, "hour": before["date"] // 3600 % 24, "minute": before["date"] // 60 % 60}
    public = recipe("org.hackerelite.base:missions.trace.public", {"payment": payment, "difficulty": difficulty}, {
        "rank": recipe("org.hackerelite.base:desktop.status.rating.uplink." + RANKS[acceptance].lower().replace("-", "_"))})
    details = {"contact": contact, "location": location, "address": address, "account": account,
               "amount": case.get("amount", 500), "password": password}
    mission = {"id": before["mission_board"]["next_mission_id"], "type": 6, "difficulty": difficulty,
        "payment": payment, "payment_status": 0, "target": address, "data": "", "display_file": "", "links": [address],
        "trace_hacker": hacker, "trace_receiver": receiver,
        "codes": [{"address": address, "value": f"NAME:'{account}', CODE:'{password}'"}],
        "employer": recipe("org.hackerelite.base:world.company.name", {"company": "Fixture Company"}),
        "contact": contact, "description": recipe(PREFIX + "description"),
        "details": recipe(PREFIX + "details", details, {"incident_date": recipe("org.hackerelite.base:calendar.short", fields)}),
        "contact_terms": {"maximum_payment": int(F(payment) * F(1.1)), "money_reason": recipe(PREFIX + "money_reason"),
            "target_information": recipe(PREFIX + "target"), "security_information": recipe(PREFIX + "security")}}
    if player and not custom:
        mission["npc_priority"] = True
    when = f'{fields["hour"]:02}:{fields["minute"]:02}, {fields["day"]}-{fields["month"]}-{fields["year"]}'
    amount = case.get("amount", 500)
    return {"outcome": 0, "seed": seed, "next": mission["id"] + 1,
        "offer": {"mission": mission, "date": date, "minimum_rating": min(difficulty, 10), "accept_rating": acceptance,
                  "public_details": public},
        "text": {"description": "Trace an unauthorised money transfer", "employer": "Fixture Company",
            "public": f"Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\nAn UplinkRating of {RANKS[acceptance]} or above will be sufficient for automatic acceptance.\n\n",
            "details": f"One of our bank accounts was recently hacked, and funds were transfered to an unknown account.Use any methods necessary to trace this hacker.\nOur compromised account is at:\n{location}\n IP    : {address}\n ACCNO : {account}\nThe access code to the hacked account is {password}\n(The username is the account number)\nThe amount transfered was {amount} credits.\nThis occured around {when}\n\nYou are authorised to access the compromised account.\n\nOnce you have traced the hacker, send his name to us at\n{contact} and we will take matters further if necessary.\n\nEND"}}


def run(binary, data, base, root, cases, replacement=None):
    write_json(root / "cases.json", cases)
    command = [str(binary), str(data), str(base), str(root)]
    if replacement:
        command.append(str(replacement))
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert result.returncode == 0, result.stderr
    assert result.stderr == "", result.stderr
    return json.loads(result.stdout)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite transfer investigation ") as folder:
        root = Path(folder)
        seeds = [1, 3, 8, 26, 31, 110, 322, 12345, 24680, 0xffffffff]
        def gate_value(seed):
            seed ^= seed >> 13
            seed ^= (seed << 21) & 0xffffffff
            seed ^= seed >> 11
            return ((seed * 0xDEADBF03) & 0x7fffffff) * 100 // (1 << 31)
        for gate in (29, 30):
            seeds.append(next(seed for seed in range(1, 10000) if gate_value(seed) == gate))
        cases = [{"seed": seed, "player": player, "initial": initial}
                 for seed in seeds for player in (True, False) for initial in (True, False)]
        for flag in ("alias", "same", "current", "cross", "duplicate", "missing", "missing_destination",
                     "full", "exhausted", "long_receiver", "long_hacker", "unknown_hacker", "cancelled"):
            for player in (True, False):
                cases.append({"seed": 3, "player": player, flag: True})
        cases += [{"seed": 12345, "amount": amount} for amount in (-(2**31), -1, 0, 2**31-1)]
        cases += [{"seed": seed, "player": player, "unknown_world": True} for seed in seeds for player in (True, False)]
        cases += [{"seed": seed, "player": False, "missing": True} for seed in seeds]
        cases += [{"seed":3,"renamed":True,"current":current,"shadow":shadow}
                  for current in (True,False) for shadow in (True,False)]
        cases += [{"seed":3,"player":False,"renamed":True,"shadow":True}]
        coverage = set()
        values = run(binary, data, base, root, cases)
        for case, vector in zip(cases, values, strict=True):
            want = expected(case, vector["before"], coverage)
            assert vector["actual"] == want, (case, vector["actual"], want)
        assert {"chance-29", "chance-30", "clamp", "difficulty-8", "difficulty-9"} <= coverage, coverage
        model = json.loads((base / "manifest.json").read_text())
        source = behavior_script(base, "missions.generate").read_text()
        begin = source.index("local function money_transferred")
        mutations = {
            "custom": source[:begin] + source[begin:].replace('local prefix = "org.hackerelite.base:missions.trace.transfer."', 'payment = payment + 123\n    local prefix = "org.hackerelite.base:missions.trace.transfer."').replace('host.offer_priority(id, hacker == "PLAYER")', 'host.offer_priority(id, false)'),
            "decline": source.replace('money_transferred=money_transferred', 'money_transferred=function()return "declined" end'),
            "late": source[:begin] + source[begin:].replace('return "created"', 'error("private-factory-error")'),
            "catalog": source[:begin] + source[begin:].replace('missions.trace.transfer.', 'missions.trace.transfer.missing.'),
            "no-code": source[:begin] + source[begin:].replace('host.offer_code(id, host.computer_text(target, "address"), code)', ''),
            "wrong-code": source[:begin] + source[begin:].replace('host.offer_code(id, host.computer_text(target, "address"), code)', 'host.offer_code(id, host.computer_text(target, "address"), "NAME:\'3\', CODE:\'other\'")'),
            "mutation": source.replace('money_transferred=money_transferred', 'money_transferred=function()host.financial_credit(2,50,1)return "declined" end'),
            "budget": source.replace('money_transferred=money_transferred', 'money_transferred=function()while true do end end'),
            "load": 'host.transfer_amount()\n' + source,
        }
        custom_cases = [{"seed": 3}, {"seed": 12345}, {"seed": 3, "player": False}]
        for name, script in mutations.items():
            replacement = root / name
            manifest = gameplay_pack(replacement)
            manifest.update(id="org.example.money-investigation", dependencies={"org.hackerelite.base": model["version"]})
            manifest["requires"] += ["mission-generation-v15", "messageformat-v1"]
            declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
            declaration["script"] = "scripts/flow.lua"
            manifest["behaviors"] = {"factory": declaration}
            manifest["replacements"] = {"org.hackerelite.base:missions.generate": "factory"}
            write_json(replacement / "manifest.json", manifest)
            (replacement / "scripts/flow.lua").write_text(script)
            output = run(binary, data, base, root, custom_cases, replacement)
            for case, vector in zip(custom_cases, output, strict=True):
                if name == "custom":
                    want = expected(case, vector["before"], coverage, custom=True)
                elif name == "decline":
                    want = {"outcome": 4, "seed": case["seed"], "next": 2, "offer": None, "text": None}
                elif name in ("late", "catalog", "no-code", "wrong-code"):
                    baseline = expected(case, vector["before"], coverage)
                    want = baseline if baseline.get("outcome") == 2 else {"error": True}
                else:
                    want = {"error": True}
                assert vector["actual"] == want, (name, case, vector["actual"], want)
        manifest["requires"] = ["mission-generation-v10" if value == "mission-generation-v15" else value
                                for value in manifest["requires"]]
        write_json(replacement / "manifest.json", manifest)
        rejected = subprocess.run([str(binary), str(data), str(base), str(root), str(replacement)],
                                  capture_output=True, text=True, timeout=30)
        assert rejected.returncode == 1 and "mission-generation-v10" in rejected.stderr, rejected.stderr
        print(f"{len(cases)} independent native factory vectors and {len(mutations)} replacement/failure contracts passed")
