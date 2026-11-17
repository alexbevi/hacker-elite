# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent original-evidence and signed balance oracle for type-7 queries."""
from pathlib import Path
import copy
import itertools
import json
import random
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def signed(value):
    value %= 2**32
    return value if value < 2**31 else value - 2**32


def account(balance, logs=()):
    return dict(balance=balance, logs=list(logs))


def entry(kind=6, counterpart="5.6.7.8 -34", amount="300", **extra):
    return dict(type=kind, data=[counterpart, amount, "ignored receiver"], **extra)


def case(**changes):
    return dict({"from": "1.2.3.4", "from_no": 12, "to": "5.6.7.8", "to_no": -34,
                 "amount": 300, "source_start": 1000, "destination_start": 200,
                 "source": account(1000), "destination": account(200)}, **changes)


def expected(value):
    source, destination = value["source"], value["destination"]
    if source is None or destination is None:
        return "unsupported"
    for bank, kind, address, number in [(source, 6, value["to"], value["to_no"]),
                                        (destination, 7, value["from"], value["from_no"])]:
        for record in bank["logs"]:
            if record is None or record["type"] != kind:
                continue
            counterpart, amount = record["data"][:2]
            if counterpart is None or amount is None:
                return "unsupported"
            haystack = counterpart.encode("utf-8")
            if (address.encode("utf-8") in haystack and str(number).encode() in haystack
                    and amount == str(value["amount"])):
                return "completed"
    limits = (signed(value["source_start"] - value["amount"]),
              signed(value["destination_start"] + value["amount"]))
    if source["balance"] <= limits[0] and destination["balance"] >= limits[1]:
        return "completed"
    unchanged = (source["balance"] == value["source_start"], destination["balance"] == value["destination_start"])
    return "not-transferred" if any(unchanged) else "incorrect-amount"


def vectors():
    result = []
    boundaries = [-2**31, -1, 0, 1, 2**31-1]
    for source, destination, amount, offset in itertools.product(boundaries, boundaries, boundaries, [-1, 0, 1]):
        result.append(case(source_start=source, destination_start=destination, amount=amount,
                           source=account(signed(source-amount+offset)),
                           destination=account(signed(destination+amount+offset))))
    rng = random.Random(7431)
    for _ in range(240):
        values = [rng.randrange(-2**31, 2**31) for _ in range(5)]
        result.append(case(source_start=values[0], destination_start=values[1], amount=values[2],
                           source=account(values[3]), destination=account(values[4])))
    result += [case(source=None), case(destination=None), case(source=None, destination=None),
               case(source=account(700), destination=account(500)),
               case(source=account(600), destination=account(700)),
               case(source=account(701), destination=account(500)),
               case(source=account(700), destination=account(499)),
               case(source=account(700)), case(destination=account(500))]
    incoming = entry(7, "1.2.3.4 12")
    for logs in [[entry()], [None, entry()], [entry(), entry(counterpart=None)],
                 [entry(counterpart=None), entry()], [entry(amount=None)], [entry(counterpart="")],
                 [entry(amount="0300")], [entry(amount="300 ")], [entry(counterpart="x5.6.7.8z -340")],
                 [entry(counterpart="5.6.7.8 34")], [entry(7)], [entry(-1, None, None)],
                 [entry(6, None, None, visible=True, visible_data=["5.6.7.8 -34", "300", "ignored"])],
                 [entry(6, "wrong", "1", visible=True, visible_data=["5.6.7.8 -34", "300", "ignored"])],
                 [entry(6, "5.6.7.8 -34", "300", visible=True, visible_data=[None, None, None])]]:
        result.append(case(source=account(1000, logs)))
        result.append(case(source=account(1000, logs), destination=account(200, [incoming])))
    for logs in [[incoming], [None, incoming], [entry(7, None, "300")], [entry(7, "1.2.3.4 120", "300")],
                 [entry(7, "1.2.3.4 -12", "300")], [entry(7, "1.2.3.4 12", "0300")]]:
        result.append(case(destination=account(200, logs)))
    result.append(case(source=account(1000, [entry()]), destination=account(200, [entry(7, None, None)])))
    result.append(case(source=account(1000, [dict(entry(), data=["5.6.7.8 -34", "300", None])])))
    # The account-number substring may occur inside the bank address itself.
    result.append(case(to_no=7, source=account(1000, [entry(counterpart="5.6.7.8")])))
    for amount in boundaries:
        result.append(case(amount=amount, source=account(1000, [entry(amount=str(amount))])))
    alias = case(to="1.2.3.4", to_no=12, source_start=1000, destination_start=1000)
    for balance, logs in [(1000, []), (1000, [entry(counterpart="1.2.3.4 12")]),
                          (1000, [entry(7, "1.2.3.4 12")]), (-2**31, [None])]:
        result.append(dict(alias, source=account(balance, logs), destination=account(balance, logs)))
    absent = entry(amount="0300")
    result.append(case(source=account(1000, [absent]*4096), destination=account(200, [entry(7, "1.2.3.4 12", "0300")]*4096)))
    result.append(case(source=account(1000, [None]*4095+[entry()])))
    counterpart = "5.6.7.8 -34"
    result.append(case(source=account(1000, [entry(counterpart="x"*(32768-len(counterpart))+counterpart)])))
    return result


def fixtures(root, base):
    model = json.loads((base / "manifest.json").read_text())
    scripts = {
        "custom": '''local used=false; return {evaluate=function(s,sn,d,dn,a,s0,t0)
assert(not used and s=="1.2.3.4" and sn==12 and d=="5.6.7.8" and dn==-34)
assert(a==300 and s0==1000 and t0==200);used=true
if host.known("source") then assert(host.balance("source")==1000) end
return "completed" end}''',
        "observations": '''return {evaluate=function()
assert(host.known("source") and host.balance("source")==-7 and host.log_count("source")==1)
assert(host.log_exists("source",0) and host.log_type("source",0)==6 and host.log_data_mask("source",0)==5)
assert(host.log_data("source",0,0)=="counterpart" and host.log_data("source",0,2)=="é")
assert(host.contains("xéy","é") and not host.contains("é","É"))
return "incorrect-amount" end}''',
        "module": 'error("account-change-private-marker")',
        "side": 'host.known("bad")', "index": 'host.log_exists("source",4096)',
        "hole": 'host.log_type("source",0)', "field": 'host.log_data("source",1,3)',
        "null-data": 'host.log_data("source",1,0)', "unknown-balance": 'host.balance("source")',
        "load-host": 'host.known("source");return {evaluate=function() return "completed" end}',
        "result": 'return "invalid"', "return": 'return nil', "budget": 'while true do end',
    }
    for name in [*scripts, "feature", "schema", "signature", "extra-export"]:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest["id"] = "org.example.account-change"
        manifest["dependencies"] = {"org.hackerelite.base": model["version"]}
        manifest["requires"].append("account-change-mission-v1")
        rule = copy.deepcopy(model["behaviors"]["missions.account-change"])
        rule["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"query": rule}
        manifest["replacements"] = {"org.hackerelite.base:missions.account-change": "query"}
        if name == "feature": manifest["requires"].remove("account-change-mission-v1")
        if name == "schema": rule["state_schema"] = "org.example.state.v1"
        if name == "signature": rule["exports"]["evaluate"]["arguments"] = []
        if name == "extra-export": rule["exports"]["extra"] = copy.deepcopy(rule["exports"]["evaluate"])
        if name == "budget": rule["limits"]["instructions"] = 1000
        source = scripts.get(name, scripts["custom"])
        if name in {"side", "index", "hole", "field", "null-data", "unknown-balance"}:
            source = 'return {evaluate=function() '+source+';return "completed" end}'
        if name in {"result", "return", "budget"}:
            source = 'return {evaluate=function() '+source+' end}'
        (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")
        write_json(folder / "manifest.json", manifest)


if __name__ == "__main__":
    binary, data, base = [Path(x).resolve() for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite account change ") as directory:
        root = Path(directory)
        cases = vectors()
        write_json(root / "vectors.json", cases)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root), "vectors"], capture_output=True, text=True, timeout=120)
        assert result.returncode == 0, result.stderr
        actual = json.loads(result.stdout)
        wanted = [expected(value) for value in cases]
        assert len(actual) == len(wanted)
        for i, (observed, reference) in enumerate(zip(actual, wanted)):
            assert observed == reference, (i, observed, reference, cases[i])
        assert set(actual) == {"completed", "not-transferred", "incorrect-amount", "unsupported"}
        result = subprocess.run([str(binary), str(data), str(base), str(root), "custom"], capture_output=True, text=True, timeout=60)
        assert result.returncode == 0, result.stderr
        assert "account-change-private-marker" not in result.stdout + result.stderr
        print(len(cases), "independent account-change evidence/balance vectors passed")
        print(result.stdout, end="")
