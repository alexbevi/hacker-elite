# SPDX-License-Identifier: GPL-3.0-or-later
"""Native caught connection selection, evidence, reset and rollback."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

PUBLIC="10.20.30.40"
TARGET="10.20.30.99"


def expected(test,before,custom=False):
    if test.get("cancelled"):
        return None
    if test.get("actor")=="player":
        return None if test.get("player_connected") and (custom or test["action"] & 1) else before
    chosen=custom or test["action"] & 1
    if not chosen:
        return before
    if test.get("unknown_connection"):
        return None
    route=test.get("route",[PUBLIC,TARGET])
    if not route or route[-1]!=TARGET:
        return before
    if len(route)<2 or test.get("unknown_local") or test.get("full_logs"):
        return None
    after=copy.deepcopy(before)
    person=after["population"]["people"][0] if test["actor"]=="person" else after["actor_world"]["mailboxes"][0]
    owner=person["name"] if test["actor"]=="person" else after["company_world"]["companies"][0]["mailbox"]
    bank=after["company_world"]["computers"][-1]["logs"]
    suspicious=test.get("trace",1)!=0 and test.get("cursor",0)!=len(route)-1
    marked=suspicious and route[-2]==PUBLIC
    if marked:
        for value in bank[0].values():value["suspicious"]=1
    entry=dict(date=after["date"],source=route[-2],owner=owner,type=3,suspicious=int(suspicious and not marked),data=[None]*3)
    bank.append(dict(visible=entry,original=copy.deepcopy(entry)))
    person["remote_host"]=person["local_host"]
    person["connection"]=dict(trace=0,cursor=0,route=[person["local_host"]])
    return after


def invoke(binary,data,base,root,cases,variant="default"):
    write_json(root/"cases.json",cases)
    result=subprocess.run([str(binary),str(data),str(base),str(root),variant,"connection"],capture_output=True,text=True,timeout=120)
    assert result.returncode==0,result.stderr
    assert "connection-private-marker" not in result.stderr
    return json.loads((root/"observed.json").read_text())


if __name__=="__main__":
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="he caught connection é ") as folder:
        root=Path(folder)
        cases=[dict(action=action,actor=actor) for action in range(32) for actor in ["person","mailbox"]]
        cases += [dict(action=1,actor=actor,trace=trace,cursor=cursor)
                  for actor in ["person","mailbox"] for trace,cursor in [(0,0),(0,1),(1,-1),(1,1),(1,2),(255,2147483647)]]
        cases += [dict(action=action,actor="mailbox",**{flag:True})
                  for action in [0,1] for flag in ["unknown_connection","unknown_local","full_logs","cancelled"]]
        cases += [dict(action=action,actor="mailbox",route=route,remote_known=True)
                  for action in [0,1] for route in [[],[PUBLIC],[TARGET],[PUBLIC,"127.0.0.1",TARGET]]]
        cases += [dict(action=1,actor="player"),dict(action=1,actor="person",agent=True)]
        cases += [dict(action=action,actor="player",player_connected=True) for action in [0,1]]
        for test,result in zip(cases,invoke(binary,data,base,root,cases),strict=True):
            want=expected(test,result["before"])
            assert (result.get("after")==want if want is not None else result.get("error")),(test,result)
            if test.get("cancelled"):assert result.get("failure")==4,result
        model=json.loads((base/"manifest.json").read_text());source=behavior_script(base, "world.caught-response").read_text()
        for name,script in {
            "custom":source.replace('action & 1 ~= 0 and ',' '),
            "late":source.replace('host.disconnect() end','host.disconnect();error("connection-private-marker") end'),
            "scope":source.replace('host.target_matches()','host.change_codes()'),
            "duplicate":source.replace('host.disconnect() end','host.disconnect();host.disconnect() end'),
            "module":'host.target_matches()\n'+source,
            "budget":source.replace('host.disconnect() end','host.disconnect();while true do end end'),
        }.items():
            path=root/name;m=gameplay_pack(path);m['id']='org.example.caught-connection'
            m['requires'].append('caught-response-v3');m['dependencies']={'org.hackerelite.base':model['version']}
            d=copy.deepcopy(model['behaviors']['world.caught-response']);d['script']='scripts/flow.lua'
            m['behaviors']={'connection':d};m['replacements']={'org.hackerelite.base:world.caught-response':'connection'}
            write_json(path/'manifest.json',m);(path/'scripts/flow.lua').write_text(script)
            selected=[dict(action=action,actor=actor) for action in [0,1] for actor in ['person','mailbox']]
            for test,result in zip(selected,invoke(binary,data,base,root,selected,name),strict=True):
                want=expected(test,result['before'],True) if name=='custom' else None
                fails=name=='module' or test['action']==1
                assert (result.get('after')==want if name=='custom' else result.get('error') if fails else result.get('after')==result['before']),(name,test,result)
        forced=root/'forced';m=gameplay_pack(forced);m['id']='org.example.forced-caught'
        m['requires'].append('caught-response-v3');m['dependencies']={'org.hackerelite.base':model['version']}
        d=copy.deepcopy(model['behaviors']['world.caught-response']);d['script']='scripts/flow.lua'
        m['behaviors']={'connection':d};m['replacements']={'org.hackerelite.base:world.caught-response':'connection'}
        write_json(forced/'manifest.json',m)
        (forced/'scripts/flow.lua').write_text(source.replace('if action & 1 ~= 0 and host.target_matches() then host.disconnect() end','host.disconnect()'))
        selected=[dict(action=0,actor='person'),dict(action=0,actor='person',route=[PUBLIC,'10.20.30.41'])]
        for test,result in zip(selected,invoke(binary,data,base,root,selected,'forced'),strict=True):
            assert (result.get('error') if test.get('route') else result.get('after')==expected(test,result['before'],True)),(test,result)
        logs=behavior_script(base, "world.access-logs").read_text()
        for name,body,failure in [
            ("log-late",'local result=old(tracing,traced);error("connection-private-marker")',0),
            ("log-budget",'while true do end',1),
            ("log-unavailable",'old(tracing,traced);return false',0),
        ]:
            path=root/name;m=gameplay_pack(path);m['id']='org.example.caught-log'
            m['requires'].append('access-logs-v5');m['dependencies']={'org.hackerelite.base':model['version']}
            d=copy.deepcopy(model['behaviors']['world.access-logs']);d['script']='scripts/flow.lua'
            d['exports'].pop('console')
            d['exports'].pop('file_row')
            m['behaviors']={'logs':d};m['replacements']={'org.hackerelite.base:world.access-logs':'logs'}
            write_json(path/'manifest.json',m)
            script='local m=(function() '+logs+' end)();local old=m.disconnect;m.disconnect=function(tracing,traced) '+body+' end;return m'
            (path/'scripts/flow.lua').write_text(script)
            test=dict(action=1,actor='mailbox')
            actual=invoke(binary,data,base,root,[test],name)[0]
            assert actual.get('error') and actual.get('failure')==failure,(name,actual)
    print("Caught actor target matching, paired evidence, exact trace state, remote/reset, custom rules, saved codec and rollback passed")
