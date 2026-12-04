# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent ALL-theft birth, file placement, offer and rollback vectors."""
import copy
from fractions import Fraction as F
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from mission_generation import binary32, Random


def expected(case, date, random=None):
    random = random or Random(case.get("seed", 1))
    draw, normal = random.draw, random.normal
    kind = case.get("kind", 2)
    difficulty = max(5, int(normal(5, 2))) + {4:1,64:2}.get(kind, 0)
    deletion = case.get("deletion", False)

    def bounded(bound):
        if deletion:
            return draw(0, bound - 1)
        return int(F(draw(0, 2**31 - 1) * bound, 2**31))

    mean = difficulty*(1400 if deletion else 1500)
    payment = int(binary32(normal(mean, binary32(F(mean)*F(0.3)))))
    payment = int(F(payment, 100))*100
    payment = case.get("payment",payment)
    accept = min(10, difficulty+bounded(2))
    if not deletion:
        reuse=case.get("reuse") or case.get("provider")=="child-custom"
        if reuse:
            delivery = case.get("delivery_address", "10.20.30.40")
        else:
            occupied = case.get("occupied", [(12,13)])
            for _ in range(33):
                x,y = draw(0,592),draw(0,313)
                if not any(abs(x-a)<=1 and abs(y-b)<=1 for a,b in occupied):break
            parts=[draw(0,999) for _ in range(4)]
            delivery=".".join(map(str,reversed(parts)))
        words = ["alpha", "bravo", "charlie"] * 1250 if case.get("long_words") else ["alpha", "beta", "gamma"]
        word_slots = 100 * ((len(words) + 99) // 100)
        slot = bounded(word_slots)
        while slot >= len(words):
            slot = bounded(word_slots)
        password = words[slot]
        letters=[bounded(26) for _ in range(4)]
        username="temp"+"".join(chr(97+n) for n in reversed(letters))
    variant=bounded(4)
    count=int(normal(10,5));encrypted=int(normal(difficulty,difficulty))
    if not deletion:encrypted=min(7,encrypted)
    count,encrypted=case.get("count",count),case.get("encrypted",encrypted)
    capacity=case.get("capacity", 16 if case.get("sparse") else 20)
    files=[None,dict(id=2,title="background",size=2,encrypted=0,start=8)] if case.get("sparse") else [dict(id=1,title="Fixture data",size=2,encrypted=0,start=0)]
    files=copy.deepcopy(case.get("files", files))
    next_id=max([file["id"] for file in files if file]+[0])+1
    memory=[-1]*capacity
    for index,file in enumerate(files):
        if file:
            for slot in range(file["start"],file["start"]+file["size"]):memory[slot]=index
    total=0
    for index in range(count):
        size=int(normal(10,5));total+=size
        def placement():
            return next((start for start in range(len(memory)-size+1) if all(v<0 for v in memory[start:start+size])),None)
        start=placement()
        while start is None:
            capacity+=size;memory.extend([-1]*size);start=placement()
        file=dict(id=next_id,title=case.get("prefix","Vict")+"-"+["rsrch","corp","custmr","softw"][variant]+f" {index}.dat",size=size,encrypted=encrypted,start=start)
        next_id+=1
        slot=files.index(None) if None in files else len(files)
        if slot==len(files):files.append(file)
        else:files[slot]=file
        memory[start:start+size]=[slot]*size
    if not case.get("connected"):
        files=[file for file in files if file]
        for _ in files:
            left,right=bounded(len(files)),bounded(len(files))
            files[left],files[right]=files[right],files[left]
        start=0
        for file in files:file["start"]=start;start+=file["size"]
    for file in files:
        if file:
            for key,value in dict(type=1,compressed=0,version=1.0,software=0).items():file.setdefault(key,value)
    created=date-bounded(96)*3600-bounded(60)*60
    if not case.get("initial"):created=date
    result = dict(seed=random.state,payment=payment,difficulty=difficulty,minimum=min(10,difficulty),accept=accept,
        category=["SCIENTIFIC","CORPORATE","CUSTOMER","SOFTWARE"][variant],files=files,capacity=capacity,
        maximum=int(F(payment)*F(1.1)),date=created,maps=0,reads=0,position=1 if case.get("existing") else 0)
    if not deletion:
        result.update(delivery=delivery,password=password,username=username,security=3,count=count,total=total,
            delivery_capacity=max(case.get("delivery_capacity",30 if reuse else 100),total),maps=0 if reuse else 1,reads=1)
        if "occupied" in case and not reuse:result["location"]=[x,y]
    return result


def fixtures(root, base):
    model=json.loads((base/"manifest.json").read_text())
    source='''local delivery=host.file_server()
local code=host.account("fixture","custom-secret",3)
host.file_put("Vict-softw 0.dat",3,0)
host.offer(9,777,1,1,date,1,3,"SOFTWARE","org.example.all-theft:description","org.example.all-theft:public","org.example.all-theft:details","org.example.all-theft:money",854,code)
host.text("target","company",host.source_text("company"))
host.offer_position(host.offer_count())'''
    bodies={
        "custom":source,
        "late":source+';error("all-theft-private-marker")',
        "empty":"return nil",
        "budget":"while true do end",
        "heap":'return string.rep("x",9000000)',
        "resource":'host.resource("../private");return nil',
        "forbidden":'host.account_count();return nil',
        "wrong-code":source.replace(',854,code)',',854,"wrong")'),
        "bad-position":source.replace('host.offer_count()', '999'),
        "oversize":'host.file_resize(65537)',
        "no-account":source.replace('local code=host.account("fixture","custom-secret",3)','local code="missing"'),
        "child-budget":'host.file_server();return nil',
    }
    for name in [*bodies,"module","feature","signature"]:
        folder=root/name;manifest=gameplay_pack(folder);manifest["id"]="org.example.all-theft"
        manifest["dependencies"]={"org.hackerelite.base":model["version"]}
        if name!="feature":manifest["requires"].append("all-theft-generation-v1")
        declaration=copy.deepcopy(model["behaviors"]["missions.all-theft-generation"]);declaration["script"]="scripts/generate.lua"
        if name=="signature":declaration["exports"]["create"]["arguments"]=["boolean"]
        manifest["behaviors"]={"rule":declaration};manifest["replacements"]={"org.hackerelite.base:missions.all-theft-generation":"rule"}
        body=bodies.get(name,source)
        script='return {all_theft=function(date,initial,connected) do '+body+' end; return nil end}'
        if name=="module":script='host.employer();'+script
        if name=="child-budget":
            manifest["requires"].append("file-server-v1")
            child=copy.deepcopy(model["behaviors"]["world.file-server"]);child["script"]="scripts/factory.lua"
            manifest["behaviors"]["child"]=child;manifest["replacements"]["org.hackerelite.base:world.file-server"]="child"
            (folder/"scripts/factory.lua").write_text('return {file_server=function() while true do end end}')
        write_json(folder/"manifest.json",manifest)
        write_json(folder/"locales/en.json",{"format_version":1,"locale":"en","messages":{key:key for key in ["description","public","details","money"]}})
        (folder/"scripts/generate.lua").write_text(script)
    folder=root/"child-custom";manifest=gameplay_pack(folder);manifest["id"]="org.example.delivery"
    manifest["dependencies"]={"org.hackerelite.base":model["version"]};manifest["requires"].append("file-server-v1")
    child=copy.deepcopy(model["behaviors"]["world.file-server"]);child["script"]="scripts/factory.lua"
    manifest["behaviors"]={"child":child};manifest["replacements"]={"org.hackerelite.base:world.file-server":"child"}
    write_json(folder/"manifest.json",manifest)
    (folder/"scripts/factory.lua").write_text('return {file_server=function() return host.computer_named("Fixture Public") end}')


if __name__=="__main__":
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite ALL generation ") as directory:
        root=Path(directory);fixtures(root,base)
        cases=[dict(seed=seed,kind=kind,connected=connected,initial=initial) for seed in [1,2,4,7,42,12345,0xffffffff]
            for kind in [2,4,64] for connected,initial in [(False,True),(True,False)]]
        cases += [dict(seed=seed,sparse=True,reuse=True,missing_mask=True,connected=connected) for seed in [1,42] for connected in [False,True]]
        cases += [dict(seed=42,existing=True,initial=initial) for initial in [True,False]]
        cases += [dict(seed=42,provider="child-custom",reuse_bank=True,missing_mask=True)]
        cases += [dict(seed=42,long_words=True)]
        cases += [dict(**{key:True}) for key in ["full","cancelled","cancel_source","throw_source","empty_words","missing_mask"]]
        cases += [dict(provider=name) for name in ["custom","late","empty","budget","heap","resource","forbidden","wrong-code","bad-position","oversize","no-account","child-budget","module","feature","signature"]]
        write_json(root/"cases.json",cases);outputs=[]
        for option in [[],["--logging"]]:
            result=subprocess.run([str(binary),str(data),str(base),str(root),*option],text=True,capture_output=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert not result.stderr,result.stderr
            outputs.append(json.loads(result.stdout))
        assert outputs[0]==outputs[1],"Tracing changed ALL generation, credentials, files or RNG"
        categories=set()
        for case,actual in zip(cases,outputs[0],strict=True):
            provider=case.get("provider")
            error=any(case.get(k) for k in ["full","cancelled","cancel_source","throw_source","empty_words"]) or (case.get("missing_mask") and not (case.get("reuse") or provider=="child-custom"))
            if error or (provider and provider not in ["custom","child-custom"]):
                assert actual.get("error"),(case,actual)
                if case.get("cancelled") or case.get("cancel_source"):assert actual["reason"]==4,(case,actual)
                if provider in ["budget","child-budget"]:assert actual["reason"]==1,(case,actual)
                if provider=="heap":assert actual["reason"]==2,(case,actual)
                continue
            if provider=="custom":
                assert actual["payment"]==777 and actual["username"]=="fixture" and actual["count"]==1
                assert actual["description"]=="description" and actual["public"]=="public" and actual["details"]=="details"
                continue
            assert not actual.get("error"),(case,actual)
            values=expected(case,actual["world_date"])
            categories.add(actual["category"])
            for key,value in values.items():assert actual[key]==value,(case,key,actual[key],value)
            assert actual["links"]==["10.20.30.43",actual["delivery"]]
            assert actual["code"]==f"NAME:'{actual['username']}', CODE:'{actual['password']}'"
            assert actual["reason"]=="There will be a lot of data to copy"
            assert actual["target"]=="The data is owned by Victim Company"
            assert ("The data is stored on a LAN." in actual["public"])==(case.get("kind")==64)
            assert f'USERNAME : {actual["username"]}\nPASSWORD : {actual["password"]}' in actual["details"]
        assert categories=={"SCIENTIFIC","CORPORATE","CUSTOMER","SOFTWARE"},categories
        print(len(cases),"ALL theft default/custom generation, independent numeric/placement vectors, rollback and saved completion queries passed")
