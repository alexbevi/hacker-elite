# SPDX-License-Identifier: GPL-3.0-or-later
"""Fine factory selection, captured facts, discarded draws and replacement scope."""
from pathlib import Path
import copy
import json
import itertools
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

TARGET = "hacker-elite:missions.fine"


def expected(case, before, variant="default"):
    seed = before["random_state"]
    def draw(low, high):
        nonlocal seed
        seed ^= seed >> 13
        seed ^= (seed << 21) & 0xffffffff
        seed ^= seed >> 11
        return low + ((seed * 0xDEADBF03) & 0xffffffff) % (high-low+1)

    def scaled(bound):
        return draw(0, 0x7fffffff) * bound // (1 << 31)

    computers = before["company_world"]["computers"]
    # Independent recursive insertion tree, keyed by raw UTF-8 bytes.
    def tree(indices):
        if not indices:
            return []
        first, *rest = indices
        key = computers[first]["name"].encode()
        return ([first] + tree([i for i in rest if computers[i]["name"].encode() < key])
                + tree([i for i in rest if computers[i]["name"].encode() > key]))
    targetable = {host["address"]:host["targetable"] for host in before["hosts"]}
    eligible = [i for i in tree(list(range(len(computers))))
                if computers[i]["security"]["type"] & 8 and computers[i]["running"]
                and targetable[computers[i]["address"]] and computers[i]["company"] != "Government"]
    if any(case.get(k) for k in ["cancelled", "unknown_actor", "unknown_company", "exhausted"]) or not case.get("due", 1):
        return None
    if not eligible:
        return None
    target = computers[eligible[-1] if variant=="selection" else eligible[scaled(len(eligible))]]
    bank = next((bank for bank in before["financial"]["banks"] if bank["host"] == target["address"]),None)
    if bank is None or not bank["accounts"] or case.get("long_payer"):
        return None
    account = bank["accounts"][-1 if variant=="selection" else scaled(len(bank["accounts"]))]["number"]
    scaled(96)
    scaled(60)
    payer = before["population"]["people"][0]["name"] if case.get("npc") else "Agent"
    amount = case.get("amount",500) + (17 if variant=="custom" else 0)
    due = case.get("due",before["date"]+604800) + (60 if variant=="custom" else 0)
    if variant=="custom":
        payer += " custom"
    return {"seed":seed, "bank":target["address"], "account":account, "amount":amount, "due":due, "payer":payer}


def invoke(binary, data, base, root, cases, replacement=None):
    write_json(root/"cases.json",cases)
    command=[str(binary),str(data),str(base),str(root)]
    if replacement:command.append(str(replacement))
    result=subprocess.run(command,text=True,capture_output=True,timeout=120)
    assert result.returncode==0,result.stderr
    assert "fine-private-password" not in result.stderr and "private-fine-error" not in result.stderr
    assert not any(line.startswith("[tracing ") for line in result.stderr.splitlines()), \
        "Private fine work reported a committed trace"
    return json.loads(result.stdout)


def display_due(seconds, named_month):
    days, seconds = divmod(seconds, 86400)
    hour, seconds = divmod(seconds, 3600)
    minute, second = divmod(seconds, 60)
    months, day = divmod(days, 30)
    year, month = divmod(months, 12)
    day, year = day + 1, year + 1970
    if not named_month:
        return f"Due {hour:02d}:{minute:02d}, {day}-{month + 1}-{year}"
    names = ("January", "February", "March", "April", "May", "June",
             "July", "August", "September", "October", "November", "December")
    return f"{hour:02d}:{minute:02d}.{second:02d}, {day} {names[month]} {year}"


def verify(cases, results, variant="default"):
    destinations=set()
    for case,result in zip(cases,results,strict=True):
        before,actual=result["before"],result["actual"]
        wanted=expected(case,before,variant)
        if wanted is None:
            assert actual.get("error"),case
            continue
        assert not actual.get("error"),(case,actual)
        mission=actual["mission"];fine=mission["fine"]
        assert actual["seed"]==wanted["seed"],case
        assert fine=={"destination":{"bank":wanted["bank"],"number":wanted["account"]},
            "payer":wanted["payer"],"amount":wanted["amount"],"due_date":wanted["due"],
            "offence":before["missions"][0]["description"]},case
        assert mission["id"]==before["mission_board"]["next_mission_id"] and mission["type"]==20
        assert mission["target"]==wanted["bank"] and not mission["data"] and not mission["display_file"]
        assert (mission["payment"],mission["payment_status"],mission["difficulty"]) == ((11,2,13) if variant=="terms" else (0,-1,0))
        assert not mission["links"] and not mission.get("codes") and not mission.get("npc_priority")
        assert mission["contact"]=="internal@Fixture Company.net"
        assert mission["description"]["behavior"]==TARGET and mission["details"]["behavior"]==TARGET
        assert actual["description"]==(f"Lua fine {wanted['amount']}" if variant=="catalog" else f"Pay a {wanted['amount']}c fine")
        details=actual["details"]
        due = display_due(wanted["due"], named_month=variant != "date")
        assert mission["details"]["arguments"]["due"]["value"] == due
        assert f"BEFORE : {due}\n" in details
        for line in [f"IP : {wanted['bank']}\n",f"ACCNO : {wanted['account']}\n",f"FINE : {wanted['amount']} credits\n",
                     "Once you have paid this fine, send a mail to internal@Fixture Company.net to confirm receipt.\nEND.",
                     "Then select 'transfer' from the menu"]:
            assert line in details,(case,line,details)
        destinations.add((wanted["bank"],wanted["account"]))
    return destinations


if __name__=="__main__":
    binary,data,base=map(lambda s:Path(s).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="fine factory é ") as directory:
        root=Path(directory)
        cases=[{"seed":seed} for seed in range(1,17)]
        cases += [{"seed":12345,"npc":True,"amount":amount,"due":due} for amount,due in
                  [(-(2**31),1),(0,2**32-1),(2**31-1,1)]]
        cases += [{"seed":seed,"singleton":True} for seed in [1,8]]
        cases += [{"seed":3,"names":names} for names in
                  [["Apple","Middle","Zebra"],["Zebra","Middle","Apple"],["é","z","a"]]]
        cases += [{"seed":3,key:value} for key,value in
                  [("offline",1),("closed",2),("government",1),("no_banks",True),("empty",True),("unknown_bank",True),
                   ("cancelled",True),("unknown_actor",True),("unknown_company",True),("full",True),("exhausted",True),("due",0)]]
        cases += [{"seed":seed,"singleton":True, **({"closed":1} if closed else {}),
                   **({"untargetable":1} if untargetable else {}), **({"offline":1} if offline else {})}
                  for seed,closed,untargetable,offline in itertools.product([1,17],[False,True],[False,True],[False,True])]
        cases += [{"seed":3,"all_closed":True},{"seed":3,"all_untargetable":True}]
        cases += [{"seed":1,"long_payer":True,"npc":True}]
        cases += [{"seed":12345,"large":True}]
        cases += [{"seed":seed,"negative_accounts":True,"singleton":True} for seed in [1,7,17,0xffffffff]]
        cases += [{"seed":seed,"order":list(order)} for seed,order in itertools.product([1,17,0xffffffff],itertools.permutations(range(3)))]
        cases += [{"seed":0xffffffff,"amount":amount,"due":due} for amount,due in itertools.product([-(2**31),-1,0,2**31-1],[1,2**32-1])]
        cases += [{"seed":17,"last_id":True},{"seed":17,"npc":True,"payer_name":"é"*31+"x"}]
        results=invoke(binary,data,base,root,cases)
        destinations=verify(cases,results)
        assert len(destinations)>=4,destinations
        model=json.loads((base/"manifest.json").read_text())
        source=behavior_script(base, "missions.fine").read_text()
        def pack(name,script):
            path=root/name;manifest=gameplay_pack(path)
            manifest["id"]="org.example."+name
            manifest["dependencies"]={"hacker-elite":model["version"]}
            manifest["requires"].append("fine-mission-v2")
            declaration=copy.deepcopy(model["behaviors"]["missions.fine"])
            declaration["script"]="scripts/flow.lua"
            manifest["behaviors"]={"fine":declaration};manifest["replacements"]={TARGET:"fine"}
            (path/"scripts/flow.lua").write_text(script);write_json(path/"manifest.json",manifest)
            return path
        chosen=[{"seed":8},{"seed":12,"npc":True}]
        baseline=invoke(binary,data,base,root,chosen)
        custom=pack("fine-custom",source.replace('host.fine(bank, account, amount, due, payer,',
                    'host.fine(bank, account, amount+17, due+60, payer .. " custom",'))
        verify(chosen,invoke(binary,data,base,root,chosen,custom),variant="custom")
        terms=pack("fine-terms",source.replace('.. ".net", 0, -1, 0,','.. ".net", 11, 2, 13,'))
        verify(chosen,invoke(binary,data,base,root,chosen,terms),variant="terms")
        account_draw = 'local account = scaled_draw(accounts) + 1'
        selection = pack("fine-selection", source.replace('eligible[scaled_draw(#eligible) + 1]', 'eligible[#eligible]')
                         .replace(account_draw, 'local account = accounts'))
        verify(chosen,invoke(binary,data,base,root,chosen,selection),variant="selection")
        text_pack=pack("fine-text",source.replace('hacker-elite:missions.fine.description','org.example.fine-text:description'))
        declaration=json.loads((text_pack/"manifest.json").read_text());declaration["requires"].append("messageformat-v1")
        write_json(text_pack/"manifest.json",declaration)
        write_json(text_pack/"locales/en.json",{"format_version":1,"locale":"en","messages":{
            "description":{"format":"icu-mf1","text":"Lua fine {amount,number,::precision-integer group-off}","arguments":{"amount":"integer"}}}})
        verify(chosen,invoke(binary,data,base,root,chosen,text_pack),variant="catalog")
        original_date = '    host.fine_due_recipe("hacker-elite:calendar.long", true)\n'
        assert source.count(original_date) == 1
        legacy = pack("fine-legacy-date", source.replace(original_date, ""))
        verify(chosen, invoke(binary, data, base, root, chosen, legacy))
        date_pack = pack("fine-date", source.replace(original_date,
            '    host.fine_due_recipe("org.example.fine-date:due", false)\n'))
        declaration = json.loads((date_pack / "manifest.json").read_text())
        declaration["requires"].append("messageformat-v1")
        write_json(date_pack / "manifest.json", declaration)
        short = json.loads((base / "locales/en.json").read_text())["messages"]["calendar.short"]
        short["text"] = "Due " + short["text"]
        write_json(date_pack / "locales/en.json", {
            "format_version": 1, "locale": "en", "messages": {"due": short},
        })
        verify(chosen, invoke(binary, data, base, root, chosen, date_pack), variant="date")
        assert invoke(binary,data,base,root,chosen)==baseline
        saved=invoke(binary,data,base,root,[{"seed":8,"save_candidate":True}])[0]["actual"]
        snapshot=((root/"candidate.state").read_bytes(),(root/"candidate.state").stat().st_mtime_ns)
        erroring=pack("fine-inspection-error",'error("private-fine-error")')
        inspected=invoke(binary,data,base,root,[{"seed":8,"inspect":True}],erroring)[0]["inspected"]
        assert inspected["missions"][-1]==saved["mission"] and inspected["random_state"]==saved["seed"]
        assert snapshot==((root/"candidate.state").read_bytes(),(root/"candidate.state").stat().st_mtime_ns)
        saved_date = invoke(binary, data, base, root, [{"seed": 8, "save_candidate": True}], date_pack)[0]["actual"]
        inspected_date = invoke(binary, data, base, root, [{"seed": 8, "inspect": True}], erroring)[0]["inspected"]
        assert inspected_date["missions"][-1] == saved_date["mission"]
        assert inspected_date["random_state"] == saved_date["seed"]
        emission=source[source.index('    host.fine('):source.index('\n    return nil')]
        bad_scripts=[
            'error("private-fine-error")',
            'return {generate=function() end}',
            source.replace('amount, due, payer, "internal@"','2147483648, due, payer, "internal@"'),
            source.replace('amount, due, payer, "internal@"','amount, 4294967296, payer, "internal@"'),
            source.replace(account_draw,'local account = accounts+1'),
            source.replace('scaled_draw(96)\n    scaled_draw(60)','error("private-fine-error")'),
            'host.computer_count(); '+source,
            source.replace(emission,emission+'\n'+emission),
            source.replace('"internal@" .. host.company_name() .. ".net"','string.rep("x",128)'),
            source.replace('"hacker-elite:missions.fine.description"','"hacker-elite:missing.fine"')]
        bad_scripts += [
            source.replace(original_date, original_date + original_date),
            source.replace(original_date, '    host.fine_due_recipe("org.example.undeclared:due", false)\n'),
            source.replace(original_date, '    host.fine_due_recipe("hacker-elite:calendar.short", true)\n'),
            source.replace('computer_targetable', 'computer_open'),
            source.replace('host.fine(bank, account, amount,','host.fine(bank, account, amount / 1,'),
            source.replace('.. ".net", 0, -1, 0,','.. ".net", 0, -1, -1,'),
            source.replace('amount, due, payer, "internal@"','amount, due, "", "internal@"'),
            source.replace('return nil','return false')]
        for i,script in enumerate(bad_scripts):
            broken=pack(f"fine-bad-{i}",script)
            actual=invoke(binary,data,base,root,[{"seed":1,"diagnostics":True}],broken)[0]["actual"]
            assert actual.get("error"),(i,actual)
        for label,script,failure in [
            ("instructions",source.replace('return nil','while true do end'),1),
            ("heap",source.replace('return nil','local x=string.rep("x",16000000);return nil'),2),
            ("host-calls",source,3)]:
            limited=pack("fine-limit-"+label,script)
            declaration=json.loads((limited/"manifest.json").read_text())
            if label=="host-calls":declaration["behaviors"]["fine"]["limits"]["host_calls"]=1
            write_json(limited/"manifest.json",declaration)
            actual=invoke(binary,data,base,root,[{"seed":1}],limited)[0]["actual"]
            assert actual.get("failure")==failure,(label,actual)
        retired=pack("fine-retired-feature",source)
        manifest=json.loads((retired/"manifest.json").read_text())
        manifest["requires"]=["fine-mission-v1" if feature=="fine-mission-v2" else feature for feature in manifest["requires"]]
        write_json(retired/"manifest.json",manifest)
        rejected=subprocess.run([str(binary),str(data),str(base),str(root),str(retired)],capture_output=True,text=True,timeout=30)
        assert rejected.returncode!=0 and "unsupported" in rejected.stderr.lower(),rejected.stderr
        print("Fine factory targetable/running selection, ignored openness, default/custom, RNG and saved checks passed")
