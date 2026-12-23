# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent financial selection/order/numeric/RNG and custom generation checks."""
from fractions import Fraction as F
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from mission_generation import binary32, prepare_generation_resources

WEIGHTS = {
    0: [0, 30, 30, 15, 25],
    1: [0, 40, 40, 5, 15],
    3: [0, 15, 15, 10, 60],
    7: [0, 10, 5, 15, 15, 0, 0, 30, 25],
    10: [0, 0, 0, 0, 0, 30, 0, 30, 10, 0, 30],
}
RANKS = ["Unregistered", "Registered", "Beginner", "Novice", "Confident", "Intermediate", "Skilled",
         "Experienced", "Knowledgeable", "Uber-skilled", "Professional", "Elite", "Mage", "Expert",
         "Veteran", "Techno-mage", "TERMINAL"]
DESCRIPTIONS = ["Find financial details of one of our associates", "Client interested in financial data on an enemy", "Trace a recent balance transfer"]
REQUESTS = ["We are interested in this man's bank balance.\nOpen his account and send his balance to us.\n",
            "We are interested in this man's financial situation.\nOpen his account and determine the size of his loan. Send this information to us.\n"]


def expected(case, date, initial_financial, coverage=None):
    coverage = set() if coverage is None else coverage
    financial = copy.deepcopy(initial_financial)
    seed, offers, next_id = case["seed"], [], 2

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

    banks = []
    if not any(case.get(flag) for flag in ["offline", "protected", "government", "player_only"]):
        owner = "Agent" if case.get("alias_player") else "agent" if case.get("lower_owner") else "Saved owner é"
        accounts = [] if case.get("no_accounts") else [(50, owner), (3, "Other owner"), (6, owner)]
        banks.append(("10.20.30.41", "Lua Financial Store é", accounts))
    if case.get("player_only") or case.get("two_banks"):
        banks.append(("player", "Current customer bank", [(50, "Agent")]))
    if case.get("extra_bank"):
        banks.insert(0, ("10.20.30.40", "Second financial bank", [(11, "Other owner"), (88, owner)]))
    if case.get("empty_extra_bank"):
        banks.insert(0, ("10.20.30.40", "Second financial bank", []))

    def entry(address, number):
        return next(a for b in financial["banks"] if b["host"] == address for a in b["accounts"] if a["number"] == number)

    def wrap(value):
        return (value + 2**31) % 2**32 - 2**31

    for _ in range(1 if case["live"] else 20):
        value = int(F(draw(0, 0x7fffffff), 1 << 31) * 100)
        total, kind = 0, 0
        for candidate, weight in enumerate(WEIGHTS[case["rank"]]):
            total += weight
            if value < total:
                kind = candidate
                break
        while scaled(2 if case.get("government") else 1) != 0:
            pass
        if kind in [1, 2]:
            draw(0, 1)  # The file branch coin precedes its empty target-pool guard.
        elif kind == 4:
            family = scaled(3)
            normal(3 + family, 2)  # Difficulty comes before the missing service lookup.
        elif kind == 3 and banks:
            address, location, accounts = banks[scaled(len(banks))]
            if case.get("phase") in ["unknown", "empty"]:
                continue
            difficulty = int(normal(5, 2))
            payment = int(normal(6000, 1800)) if difficulty < 5 else int(normal(difficulty * 1200, binary32(F(difficulty * 1200) * F(0.3))))
            difficulty = max(5, difficulty)
            acceptance = min(10, difficulty + scaled(2))
            payment = int(F(payment, 100)) * 100
            if not accounts:
                coverage.add("empty-source")
                continue
            account, owner = accounts[scaled(len(accounts))]
            if owner == "Agent":
                coverage.add("source-player-name")
                continue
            subtype = scaled(3)
            receiver = None
            if subtype == 2:
                destination, _, destination_accounts = banks[scaled(len(banks))]
                if not destination_accounts:
                    coverage.add("empty-receiver")
                    continue
                destination_account, receiver = destination_accounts[scaled(len(destination_accounts))]
                if (destination, destination_account) == (address, account):
                    coverage.add("same-reference")
                    continue
                if destination == "player" or address == "player":
                    coverage.add("player-reference")
                    continue
                if receiver == "Agent": coverage.add("npc-player-name")
                amount = int(F(int(normal(1000000, 700000)), 100000)) * 100000
                source_value, destination_value = entry(address, account), entry(destination, destination_account)
                prior = source_value["balance"]
                source_value["balance"] = wrap(prior + amount)
                if source_value["balance"] != prior + amount: coverage.add("credit-wrap")
                if amount > 0 and source_value["balance"] >= amount:
                    coverage.add("transferred")
                    if destination != address: coverage.add("cross-bank")
                    if owner == receiver: coverage.add("same-person")
                    source_value["balance"] = wrap(source_value["balance"] - amount)
                    destination_value["balance"] = wrap(destination_value["balance"] + amount)
                    for account_value, kind, opposite, opposite_number, opposite_owner in [
                            (source_value, 6, destination, destination_account, receiver),
                            (destination_value, 7, address, account, owner)]:
                        log = {"date": date, "source": address, "owner": owner, "type": kind,
                               "suspicious": 0, "data": [f"{opposite} {opposite_number}", str(amount), opposite_owner]}
                        account_value["logs"].append({"visible": log, "original": copy.deepcopy(log)})
                else: coverage.add("refused")
            created = date - scaled(96) * 3600 - scaled(60) * 60
            if case["live"]:
                created = date
            public = (f"Payment for this job is {payment} credits.\nThis job has been assigned an Uplink difficulty of {difficulty}.\n"
                      f"An UplinkRating of {RANKS[acceptance]} or above will be sufficient for automatic acceptance.\n\n")
            request = REQUESTS[subtype] if subtype < 2 else "This individual is the subject of an internal investigation into corruption:\n"
            tail = "" if subtype < 2 else "He recently transfered a sizable amount of money to another account.Trace this account and find the name of the receiver of this money."
            details = (f"Break into the following well known financial institute:\nTARGET COMPUTER DATA :\n   LOCATION: {location}\n   IP      : {address}\n\n\n" +
                       request + f"NAME : {owner}\nACCNO: {account}\n" + tail + "\nSend a notice of completion to\ninternal@Fixture Company.net\n\nEND")
            offers.append({"id": next_id, "account": account, "owner": owner,
                "mode": "Balance" if subtype == 0 else "Loan" if subtype == 1 else "TraceTransfer", "receiver": receiver, "difficulty": difficulty, "payment": payment,
                "minimum": min(10, difficulty), "accept": acceptance, "date": created,
                "maximum": int(F(payment) * F(1.1)), "description": DESCRIPTIONS[subtype],
                "public": public, "details": details, "employer": "Fixture Company",
                "target": address, "contact": "internal@Fixture Company.net",
                "money": "The data is highly personal, and well protected", "target_info": "Nobody you would know."})
            next_id += 1
    offers.sort(key=lambda o: -o["date"])
    return {"seed": seed, "next": next_id, "offers": offers, "financial": financial}


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    parent = behavior_script(base, 'missions.generate').read_text()
    start = parent.index('        if kind == 1 or kind == 2 then')
    end = parent.index('        elseif kind == 3 then', start)
    # Retain the default rank/employer/family draws; this matrix owns financial jobs.
    parent = parent[:start] + '        if kind == 1 or kind == 2 then\n            host.random(0, 1)\n' + parent[end:]
    start = parent.index('        elseif kind == 7 then')
    end = parent.index('        elseif kind == 4 then', start)
    parent = parent[:start] + parent[end:]
    folder = root / 'financial-parent'
    manifest = gameplay_pack(folder)
    manifest['id'] = 'org.example.financial-parent'
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    manifest['requires'].append('mission-generation-v17')
    declaration = copy.deepcopy(model['behaviors']['missions.generate'])
    declaration['script'] = 'scripts/generation.lua'
    manifest['behaviors'] = {'generate': declaration}
    manifest['replacements'] = {'org.hackerelite.base:missions.generate': 'generate'}
    write_json(folder / 'manifest.json', manifest)
    (folder / declaration['script']).write_text(parent)
    source = '''local function generate(date)
      assert(host.financial_bank(2) and host.financial_count(2)==3)
      assert(host.financial_number(2,1)==50 and host.financial_number(2,2)==3 and host.financial_number(2,3)==6)
      assert(host.financial_owner(2,6)=="Saved owner é")
      host.random(0,99)
      local id=host.financial_offer(1,2,6,"Loan",7,777,0,0,date,
        "org.hackerelite.base:world.company.name","org.example.financial-generation:description",
        "org.example.financial-generation:public","org.example.financial-generation:details")
      host.offer_text(id,"employer","company",host.company_name(1))
      host.offer_integer(id,"details","account",6)
      host.offer_contact(id,999,"org.example.financial-generation:money","org.hackerelite.base:missions.financial.target","")
      return nil
    end
    return {file_completed=function()return "declined" end,money_transferred=function() return "declined" end,computer_hacked=function() return "declined" end,initialize=generate,generate=generate,next_deadline=function(date,initial)return initial and date or date+300 end}
    '''
    changes = {
        "custom": source, "module": "host.financial_bank(2)\n" + source,
        "late": source.replace("return nil", 'error("financial-generation-private-marker")'),
        "old-feature": source,
        "mode": source.replace('1,2,6,"Loan"', '1,2,6,"TraceTransfer"'),
        "number": source.replace('1,2,6,"Loan"', '1,2,2147483648,"Loan"'),
        "absent": source.replace('1,2,6,"Loan"', '1,2,99,"Loan"'),
        "other-bank": source.replace('1,2,6,"Loan"', '1,1,6,"Loan"'),
        "index": source.replace('host.financial_number(2,1)', 'host.financial_number(2,0)'),
        "read-only": source.replace('host.random(0,99)', 'host.transfer(1,2,3)'),
        "budget": source.replace('host.random(0,99)', 'while true do end'),
        "cadence-host": source.replace('return initial and date or date+300', 'host.financial_count(2);return date+300'),
    }
    trace = source.replace('host.random(0,99)', 'assert(not host.financial_player_account(2,50) and host.financial_player_account(3,50));host.financial_credit(2,50,1000);host.financial_transfer(2,50,2,3,300,host.financial_person(2,50))').replace('host.financial_offer(1,2,6,"Loan"', 'host.financial_trace_offer(1,2,50,host.financial_owner(2,3)').replace('"details","account",6', '"details","account",50')
    changes.update({
        "trace-custom": trace,
        "trace-long": trace.replace('1,2,50,host.financial_owner(2,3)', '1,2,50,string.rep("x",64)'),
        "trace-utf8": trace.replace('1,2,50,host.financial_owner(2,3)', '1,2,50,string.char(255)'),
        "trace-late": trace.replace('return nil', 'error("financial-generation-private-marker")'),
        "trace-current": trace.replace('host.financial_credit(2,50,1000)', 'host.financial_credit(3,50,1000)'),
        "trace-number": trace.replace('host.financial_credit(2,50,1000)', 'host.financial_credit(2,50,2147483648)'),
        "trace-actor": trace.replace('host.financial_person(2,50)', '999'),
        "trace-module": 'host.financial_credit(2,50,1000)\n'+trace,
        "trace-zero": trace.replace('host.financial_credit(2,50,1000)', 'host.financial_credit(2,50,-2147483648)').replace('2,50,2,3,300,', '2,50,2,3,0,'),
    })
    for name, script in changes.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["id"] = "org.example.financial-generation"
        pack["dependencies"] = {"org.hackerelite.base": model["version"]}
        pack["requires"].extend(["messageformat-v1", "mission-generation-v8" if name == "old-feature" else "mission-generation-v15"])
        declaration = copy.deepcopy(model["behaviors"]["missions.generate"])
        declaration["script"] = "scripts/generate.lua"
        pack["behaviors"] = {"generate": declaration}
        pack["replacements"] = {"org.hackerelite.base:missions.generate": "generate"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/generate.lua").write_text(script)
        write_json(folder / "locales/en.json", {"format_version": 1, "locale": "en", "messages": {
            "description": "Lua financial job", "public": "Lua financial offer", "money": "Lua terms",
            "details": {"format": "icu-mf1", "text": "Account {account,number,::precision-integer group-off}, contact {contact}.",
                        "arguments": {"account": "integer", "contact": "string"}}}})
    for name, script in {
        "deny": 'return {evaluate=function()return "refused" end}',
        "allow": 'return {evaluate=function()return "transferred" end}',
        "unsupported": 'return {evaluate=function()return "unsupported" end}',
        "invalid": 'return {evaluate=function()return "invented" end}',
        "failure": 'return {evaluate=function()error("financial-generation-private-marker") end}',
        "budget": 'return {evaluate=function()while true do end end}',
    }.items():
        folder = root / ("trace-bank-"+name)
        pack = gameplay_pack(folder)
        pack["id"] = "org.example.trace-bank"
        pack["dependencies"] = {"org.hackerelite.base": model["version"]}
        pack["requires"].append("bank-transfer-v1")
        declaration = copy.deepcopy(model["behaviors"]["bank.transfer"])
        declaration["script"] = "scripts/flow.lua"
        pack["behaviors"] = {"bank": declaration}
        pack["replacements"] = {"org.hackerelite.base:bank.transfer": "bank"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/flow.lua").write_text(script)


if __name__ == "__main__":
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite financial generation ") as directory:
        root = Path(directory)
        fixtures(root, base)
        prepare_generation_resources(root / "scheduled-resources")
        cases = [{"seed": seed, "rank": rank, "live": live} for seed in [1, 12345, 24680, 0xdeadbeef, 0xffffffff]
                 for rank in [0, 1, 3, 7, 10] for live in [False, True]]
        cases.extend(dict(seed=seed, rank=3, live=True, solvent=True, lifecycle_mode=mode)
                     for seed, mode in [(21, "Balance"), (8, "Loan"), (34, "TraceTransfer")])
        # This standalone draw stream distinguishes direct truncation from a binary32 payment store.
        cases.extend({"seed": 2854037, "rank": 0, "live": live} for live in [False, True])
        for flag in ["offline", "protected", "government", "closed", "player_only", "two_banks", "lower_owner", "solvent", "extra_bank", "alias_player"]:
            cases.extend({"seed": seed, "rank": 3, "live": False, flag: True} for seed in [1, 12345, 24680])
        for flag in ["no_accounts", "empty_extra_bank"]:
            cases.extend({"seed": seed, "rank": 3, "live": live, flag: True}
                         for seed in [1, 12345, 24680] for live in [False, True])
        # A populated source selects TraceTransfer and then draws the empty bank as its receiver.
        cases.extend({"seed": 72, "rank": 3, "live": live, "empty_extra_bank": True}
                     for live in [False, True])
        cases.extend({"seed": seed, "rank": 3, "live": live, "solvent": True, "extra_bank": True,
                      "alias_player": alias} for seed in [1, 3, 6, 13, 12345, 24680, 0xffffffff]
                     for live in [False, True] for alias in [False, True])
        cases.extend({"seed": 34, "rank": 3, "live": live, "two_banks": True, "solvent": True}
                     for live in [False, True])
        # TraceTransfer selects an NPC receiver whose name matches the registered handle.
        cases.append({"seed": 34, "rank": 3, "live": True, "alias_player": True})
        for phase in ["unknown", "empty"]:
            cases.extend({"seed": seed, "rank": 3, "live": False, "phase": phase} for seed in [1, 12345, 24680])
        write_json(root / "cases.json", cases)
        scheduled_declines = []
        for reason, seed in [("empty-receiver", 72), ("empty-source", 34)]:
            case = dict(seed=seed, rank=3, live=True, empty_extra_bank=True)
            decline_coverage = set()
            declined = expected(case, 200000000, None, decline_coverage)
            assert decline_coverage == {reason} and not declined["offers"]
            scheduled = dict(case, name=reason, declined_seed=declined["seed"])
            if reason == "empty-source":
                resumed = expected(dict(case, seed=declined["seed"]), 200043200, None)
                offer, = resumed["offers"]
                assert offer["mode"] == "Loan"
                scheduled["resumed_seed"] = resumed["seed"]
                scheduled["resumed_account"] = offer["account"]
            scheduled_declines.append(scheduled)
        write_json(root / "scheduled-declines.json", scheduled_declines)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True, text=True, timeout=150)
        assert "financial-generation-private-marker" not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        vectors = [json.loads(line) for line in result.stdout.splitlines()]
        assert len(vectors) == len(cases)
        coverage = set()
        for case, vector in zip(cases, vectors):
            wanted = expected(case, vector["date"], vector.get("initial_financial"), coverage)
            assert vector["result"] == wanted, (case, vector["result"], wanted)
            mode = case.get("lifecycle_mode")
            if mode:
                offer, = wanted["offers"]
                assert offer["mode"] == mode
                assert (offer["minimum"], offer["accept"]) == ((5, 6) if mode == "Balance" else (5, 5))
            if mode == "TraceTransfer":
                before = vector["initial_financial"]["banks"][0]["accounts"]
                after = wanted["financial"]["banks"][0]["accounts"]
                assert [account["balance"] for account in after] == [1000, 1000, 1001000]
                assert [len(a["logs"]) - len(b["logs"]) for a, b in zip(after, before)] == [0, 1, 1]
        offers = [o for v in vectors for o in v["result"].get("offers", [])]
        assert {o["mode"] for o in offers} == {"Balance", "Loan", "TraceTransfer"}
        assert {o["account"] for o in offers} == {50, 3, 6, 11, 88}, {o["account"] for o in offers}
        assert not any(o["owner"] == "Agent" for o in offers)
        assert coverage >= {"same-reference", "player-reference", "npc-player-name", "credit-wrap", "transferred",
                            "cross-bank", "same-person", "refused", "source-player-name", "empty-source",
                            "empty-receiver"}, coverage
        precise = next(v for c, v in zip(cases, vectors) if c["seed"] == 2854037 and c["live"])
        assert precise["result"]["offers"][0]["payment"] == 5400
        print(f"{len(cases)} independent financial numeric/RNG/order vectors, default/custom terms, filters, no rerolls and rollback passed")
