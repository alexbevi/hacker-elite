# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent original-receipt scans, lazy linked owners and fine-only mail effects."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

TARGET="org.hackerelite.base:missions.fine-payment"
OFFENCE="Captured offence é {bank} 'quoted' %s"


def expected(case):
    result={"reads":0,"counts":0,"owners":[],"sources":[]}
    if case.get("cancelled"):
        return {**result,"error":True,"failure":4}
    if case.get("mail") and (case.get("no_claim") or case.get("sender","PLAYER")!="PLAYER" or
            case.get("mailbox","internal@Fixture Company.net")!="internal@Fixture Company.net" or
            "Captured fine description" not in case.get("body","Captured fine description")):
        return {**result,"outcome":"skipped"}
    if case.get("mail"):result["sources"]=[1]
    result["reads"]=1
    if case.get("throw_receipts"):return {**result,"error":True}
    if case["receipts"] is None:return {**result,"outcome":"unsupported"}
    def scan(payer):
        for receipt in case["receipts"]:
            if receipt is not None and receipt.get("type",7)==7:
                if receipt.get("amount") is None or receipt.get("payer") is None:return "unsupported"
                if receipt["amount"]==str(case.get("amount",500)) and receipt["payer"]==payer:return "paid"
        return None
    payer=case.get("payer","Agent");outcome=scan(payer)
    if outcome is None:
        player=case.get("player","Agent")
        if not player or len(player.encode())>63:return {**result,"error":True}
        if payer==player:
            result["counts"]=1
            if case["links"] is None:return {**result,"outcome":"unsupported"}
            for index,owner in enumerate(case["links"]):
                result["owners"].append(index)
                if case.get("throw_owner")==index:return {**result,"error":True}
                if owner is not None:
                    outcome=scan(owner)
                    if outcome is not None:break
    result["outcome"]=outcome or "unpaid"
    if case.get("late_unsupported") and result["outcome"]=="paid":
        result["outcome"]="unsupported";result["sources"]=[1,3]
    return result


def invoke(binary,data,base,root,cases,replacement=None):
    write_json(root/"cases.json",cases);command=[str(binary),str(data),str(base),str(root)]
    if replacement:command.append(str(replacement))
    result=subprocess.run(command,text=True,capture_output=True,timeout=150)
    assert result.returncode==0,result.stderr
    assert "fine-private-marker" not in result.stderr
    assert not any(line.startswith("[tracing ") for line in result.stderr.splitlines())
    return json.loads(result.stdout)


def verify(case,actual,wanted):
    for key,value in wanted.items():assert actual.get(key)==value,(case,key,value,actual)
    if case.get("mail"):
        if wanted.get("error"):
            assert actual.get("active") is False,(case,actual)
        else:
            assert actual["active"] is True
            if wanted["outcome"]=="unsupported":assert "messages" not in actual
            elif wanted["outcome"]=="skipped":assert actual["messages"]==[] and actual["completed"]==[]
            else:
                paid=wanted["outcome"]=="paid"
                assert actual["completed"]==([1] if paid else [])
                expected_body=(f"Payment of your fine has been received for the following offence: \n{OFFENCE}\n" if paid else
                    f"We have still not received payment for the following fine: \n{OFFENCE}\n\nPlease ensure this payment reaches us soon to avoid further action.")
                assert actual["messages"]==[{"sender":"internal@Fixture Company.net","subject":"Fine paid" if paid else
                    "Outstanding fine still not paid","body":expected_body}],(case,actual)


if __name__=="__main__":
    binary,data,base=map(lambda value:Path(value).resolve(),sys.argv[1:4])
    paid={"type":7,"amount":"500","payer":"Agent"}
    def case(receipts=None,links=None,**values):return {"receipts":receipts,"links":links,**values}
    cases=[case([paid]),case([None,paid]),case([{"type":6},paid]),case([]),case([],[]),case(None),
        case([{"type":7,"amount":"500","payer":"Alias"}],[None,"Alias","unread"],throw_owner=2),
        case([paid,{"type":7}],throw_owner=0),case([{"type":7},paid]),
        case([{"type":7,"amount":"250"},paid]),case([{"type":7,"payer":"Agent"},paid]),
        case([{"type":7,"amount":"500","payer":"Alias"},{"type":7}],["Alias"]),
        case([{"type":7,"amount":"250","payer":"Agent"}]*2,[]),
        case([paid],player="x"*64),case([],None,payer="Old Agent"),
        case([{"type":7,"amount":"500","payer":"Old Agent"}],payer="Old Agent",player="New Agent"),
        case([{"type":7,"amount":"500","payer":""}],[""]),
        case([],[],throw_receipts=True),case([],[],cancelled=True),case([],None,mail=True,no_claim=True),
        case([],None,mail=True,body="Unrelated body"),case([],None,mail=True,mailbox="wrong"),
        case([],None,mail=True,sender="NPC"),case([paid],mail=True),case([],[],mail=True),
        case([paid],mail=True,duplicate=True),case([paid],mail=True,late_unsupported=True)]
    cases += [case([{"type":7,"amount":amount,"payer":"Agent"}],[]) for amount in ["0500","+500","500 ","500.0",""]]
    cases += [case([{"type":7,"amount":str(amount),"payer":"Agent"}],amount=amount) for amount in [-(2**31),0,2**31-1]]
    cases += [case([{"type":7,"amount":"-0","payer":"Agent"}],[],amount=0),
        case([{"type":7,"amount":"500","payer":"agent"}],[]),
        case([{"type":7,"amount":"500","payer":"Alias"}],[None,"Other"],throw_owner=1)]
    cases += [case([{"type":7,"amount":"500","payer":f"Owner{i}"} for i in range(4096)],
        [f"Missing{i}" for i in range(255)]+["Owner4095"])]
    with tempfile.TemporaryDirectory(prefix="fine confirmation é ") as directory:
        root=Path(directory);actual=invoke(binary,data,base,root,cases)
        for row,result in zip(cases,actual,strict=True):verify(row,result,expected(row))
        model=json.loads((base/"manifest.json").read_text());source=behavior_script(base, "missions.fine-payment").read_text()
        def pack(name,script,instructions=2000000):
            path=root/name;manifest=gameplay_pack(path);manifest["id"]="org.example."+name
            manifest["dependencies"]={"org.hackerelite.base":model["version"]};manifest["requires"].append("fine-payment-v1")
            declaration=copy.deepcopy(model["behaviors"]["missions.fine-payment"]);declaration["script"]="scripts/flow.lua"
            declaration["limits"]["instructions"]=instructions
            manifest["behaviors"]={"fine":declaration};manifest["replacements"]={TARGET:"fine"}
            (path/"scripts/flow.lua").write_text(script);write_json(path/"manifest.json",manifest);return path
        for outcome in ["paid","unpaid"]:
            replacement=pack("fine-"+outcome,source.replace('evaluate=function(payer, amount)',
                'evaluate=function(payer, amount)\n    if true then return "'+outcome+'" end',1))
            chosen=[case(None),case(None,mail=True)];results=invoke(binary,data,base,root,chosen,replacement)
            for row,result in zip(chosen,results,strict=True):verify(row,result,{"outcome":outcome,"reads":0,"counts":0,"owners":[],"sources":[1] if row.get("mail") else []})
        looping=pack("fine-limit",source.replace('evaluate=function(payer, amount)','evaluate=function(payer, amount)\n    while true do end',1),instructions=1000)
        chosen=[case([paid]),case([paid],mail=True)]
        for row,result in zip(chosen,invoke(binary,data,base,root,chosen,looping),strict=True):
            verify(row,result,{"error":True,"failure":1,"reads":0,"counts":0,"owners":[],"sources":[1] if row.get("mail") else []})
        for i,script in enumerate([source.replace('evaluate=function(payer, amount)','evaluate=function(payer, amount)\n    error("fine-private-marker")',1),
                source.replace('evaluate=function(payer, amount)','evaluate=function(payer, amount)\n    if true then return "invalid" end',1)]):
            broken=pack(f"fine-error-{i}",script)
            assert all(result.get("error") for result in invoke(binary,data,base,root,chosen,broken))
        print("Fine original receipts, lazy fallback, mail gates/replies/removal, default/custom, limits, rollback and saved continuation passed")
