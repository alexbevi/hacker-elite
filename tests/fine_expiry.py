# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent fine expiry order, legal request payloads and candidate rollback."""
from pathlib import Path
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

TARGET='hacker-elite:missions.fine-expiry'


def pair(now,amount,actor='player',sequence=0,offset=0):
    player=actor=='player';name={'player':'PLAYER','person':'Saved owner é','mailbox':'internal@Fixture Company.net'}[actor]
    years=(abs(amount)//1000)*(1 if amount>=0 else -1)
    reason=f'For refusing to pay a {amount}c fine.\n'+('' if player else f'Send to jail for {years} years.\n')
    base=dict(name=name,reason=reason,gateway=-(2**31) if player else None,address=None)
    kind='gateway-seizure' if player else 'arrest'
    terminal=now+10800+offset
    return [{**base,'kind':kind+'-warning','date':now+10680+offset,'sequence':sequence,'wrapped':terminal},
            {**base,'kind':kind,'date':terminal,'sequence':sequence+1 if sequence else 0,'wrapped':None}]


def expected(case,variant='default'):
    if case.get('cancelled'):return dict(error=True,failure=4)
    now=case.get('now',100000)
    if case.get('deadline'):
        value=case.get('previous',now)+(0 if case.get('initial') else (123 if variant=='cadence' else 86400))
        return dict(date=value) if 0<value<2**32 else dict(error=True)
    rows=case.get('missions',[]);expired=[];events=[]
    for i,row in enumerate(rows,1):
        if row is None:continue
        if variant=='all' or now>row.get('due',1):
            expired.append((2**32-1) if case.get('last_id') and i==len(rows) else i)
            if variant!='no-events':
                if case.get('unknown_gateway') or now+10800>=2**32:return dict(error=True)
                events.extend(pair(now,row.get('amount',500),sequence=2+len(events)))
    if case.get('no_schedule') or (events and (case.get('full') or case.get('last_sequence'))) or len(events)+case.get('capacity',1)>256:return dict(error=True)
    events.sort(key=lambda row:(row['date'],row['sequence']))
    ids=[2**32-1 if case.get('last_id') and i==len(rows) else i for i in range(1,len(rows)+1)]
    return dict(expired=expired,remaining=[i for i in ids if i not in expired],events=events)


def invoke(binary,data,base,root,cases,replacement=None):
    write_json(root/'cases.json',cases)
    command=[str(binary),str(data),str(base),str(root)]+([str(replacement)] if replacement else [])
    result=subprocess.run(command,text=True,capture_output=True,timeout=180)
    assert result.returncode==0,result.stderr
    assert not result.stderr,result.stderr
    return json.loads(result.stdout)


def verify(case,actual,wanted):
    if isinstance(wanted,dict) and wanted.get('error'):
        assert actual.get('error'),(case,actual,wanted)
        if 'failure' in wanted:assert actual.get('failure')==wanted['failure'],(case,actual,wanted)
    else:assert actual==wanted,(case,actual,wanted)


if __name__=='__main__':
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he fine expiry é ') as directory:
        root=Path(directory)
        cases=[]
        cases += [dict(deadline=True,previous=previous,initial=initial) for previous in [1,100000,2**32-1-86400,2**32-1]
            for initial in [False,True]]
        cases += [dict(missions=rows) for rows in [[],[None],[dict(due=100000)],[dict(due=100001)],
            [dict(due=99999)],[dict(due=1),dict(due=2)],[None,dict(due=1),dict(due=100000),dict(due=2),None],
            [dict(due=1,amount=-1001),dict(due=1,amount=0),dict(due=1,amount=2**31-1)]]]
        cases += [dict(missions=[dict(due=1)],**{flag:True}) for flag in ['unknown_gateway','full','last_sequence','no_schedule','receipt','malformed_receipt','cancelled','last_id']]
        cases += [dict(missions=[dict(due=1),dict(due=1)],capacity=254),dict(missions=[],unknown_gateway=True),dict(missions=[dict(due=100000)],unknown_gateway=True),
            dict(missions=[dict(due=1)],now=2**32-1),dict(missions=[dict(due=1)]*128)]
        for row,result in zip(cases,invoke(binary,data,base,root,cases),strict=True):verify(row,result,expected(row))
        model=json.loads((base/'manifest.json').read_text());native=behavior_script(base, 'missions.fine-expiry').read_text()
        def pack(name,script,failure=None,**limits):
            path=root/name;m=gameplay_pack(path);m['id']='org.example.'+name;m['dependencies']={'hacker-elite':model['version']};m['requires']+=['fine-expiry-v2','fine-expiry-indices-v1','fine-failure-v1']
            d=copy.deepcopy(model['behaviors']['missions.fine-expiry']);d['script']='scripts/flow.lua';d['limits'].update(limits)
            m['behaviors']={'expiry':d};m['replacements']={TARGET:'expiry'}
            if failure is not None:
                f=copy.deepcopy(model['behaviors']['missions.fine-failure']);f['script']='scripts/failure.lua'
                m['behaviors']['failure']=f;m['replacements']['hacker-elite:missions.fine-failure']='failure'
                (path/'scripts/failure.lua').write_text(failure)
            (path/'scripts/flow.lua').write_text(script);write_json(path/'manifest.json',m);return path
        row=dict(missions=[dict(due=100001),dict(due=1),None,dict(due=100000)])
        all_fines=pack('expiry-all',native.replace('now > host.due(i)','true'))
        verify(row,invoke(binary,data,base,root,[row],all_fines)[0],expected(row,'all'))
        no_events=pack('expiry-no-events',native,'return {schedule=function(now,amount,player) return nil end}')
        chosen=[dict(missions=[dict(due=1)]*256,unknown_gateway=True)]
        verify(chosen[0],invoke(binary,data,base,root,chosen,no_events)[0],expected(chosen[0],'no-events'))
        cadence=pack('expiry-cadence',native.replace('previous + day','previous+123'))
        row=dict(deadline=True,previous=100000)
        verify(row,invoke(binary,data,base,root,[row],cadence)[0],expected(row,'cadence'))
        failures={
            'load':'host.mission_count();'+native,
            'check-late':native.replace('host.fail(i)','host.fail(i);error("fine-expiry-private")'),
            'ordinary-scope':native.replace('host.mission_type(i) == fine and now > host.due(i)','true'),
            'invalid-index':native.replace('host.fail(i)','host.fail(-1)'),
            'duplicate-index':native.replace('host.fail(i)','host.fail(i);host.fail(i)'),
            'float-index':native.replace('host.fail(i)','host.fail(i/1)'),
            'return':native.replace('return nil','return false'),
            'check-limit':native.replace('local function check(now)','local function check(now)\n  while true do end'),
        }
        for label,script in failures.items():
            broken=pack('expiry-'+label,script)
            row=dict(missions=[dict(due=1),None,dict(due=1)])
            actual=invoke(binary,data,base,root,[row],broken)[0]
            assert actual.get('error'),(label,actual)
            if label.endswith('limit'):assert actual.get('failure')==1,(label,actual)
        for label,limits in [('heap',dict(heap_bytes=262144)),('host',dict(host_calls=1))]:
            script=native.replace('local function check(now)','local function check(now)\n  local x=string.rep("x",2000000)') if label=='heap' else native
            limited=pack('expiry-'+label,script,**limits)
            row=dict(missions=[dict(due=1)])
            actual=invoke(binary,data,base,root,[row],limited)[0]
            assert actual.get('failure')==(2 if label=='heap' else 3),(label,actual)
        # The expiry replacement and independently selected child can both alter policy.
        failed=behavior_script(base, 'missions.fine-failure').read_text()
        shifted=pack('expiry-shifted',native,failed.replace('now + 180 * 60','now + 181 * 60').replace('now + 178 * 60','now + 179 * 60'))
        row=dict(missions=[dict(due=1),dict(due=1)])
        wanted=expected(row)
        for event in wanted['events']:
            event['date']+=60
            if event['wrapped'] is not None:event['wrapped']+=60
        verify(row,invoke(binary,data,base,root,[row],shifted)[0],wanted)
        for label,script,failure in [
            ('child-late',failed.replace('return nil','error("fine-expiry-private")'),None),
            ('child-second',failed.replace('local terminal', 'if amount==501 then error("fine-expiry-private") end;local terminal'),None),
            ('child-limit',failed.replace('local terminal','while true do end;local terminal'),1),
        ]:
            broken=pack('expiry-'+label,native,script)
            row=dict(missions=[dict(due=1),dict(due=1,amount=501)])
            actual=invoke(binary,data,base,root,[row],broken)[0]
            assert actual.get('error'),(label,actual)
            if failure is not None:assert actual.get('failure')==failure,(label,actual)
        # Cadence has no mutation hosts and requires a positive bounded integer.
        for index,expression in enumerate(['0','-1','4294967296','previous/1','host.mission_count()']):
            broken=pack('expiry-bad-deadline-'+str(index),native.replace('previous + day',expression))
            actual=invoke(binary,data,base,root,[dict(deadline=True)],broken)[0]
            assert actual.get('error'),(expression,actual)
        path = root / "named-operations"
        manifest = gameplay_pack(path)
        manifest["id"] = "org.example.fine-effects"
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["requires"].extend(("fine-expiry-v2", "fine-expiry-indices-v1", "fine-failure-v1", "fine-expiry-flow-v1"))
        entry = "missions.fine-expiry-flow"
        manifest["behaviors"] = {
            "flow": dict(model["behaviors"][entry], script="scripts/select.lua"),
            "all-fines": dict(model["behaviors"]["missions.fine-expiry"], script="scripts/check.lua"),
            "no-orders": dict(model["behaviors"]["missions.fine-failure"], script="scripts/followup.lua"),
        }
        del manifest["behaviors"]["flow"]["imports"]
        manifest["replacements"] = {f"hacker-elite:{entry}": "flow"}
        write_json(path / "manifest.json", manifest)
        (path / "scripts/select.lua").write_text("""return {run = function()
  for _ = 1, host.select_fine_expiry("org.example.fine-effects:all-fines") do
    host.select_fine_followup("org.example.fine-effects:no-orders")
    host.remove_expired_fine()
  end
  return nil
end}
""", encoding="utf-8")
        (path / "scripts/check.lua").write_text(native.replace('now > host.due(i)', 'true'), encoding="utf-8")
        (path / "scripts/followup.lua").write_text('''return {schedule=function(_, amount)
  assert(amount ~= 501)
  return nil
end}
''', encoding="utf-8")
        run_named = root / "run-named-operations"
        run_named.mkdir()
        write_json(run_named / "cases.json", [
            dict(missions=[dict(due=100001), None]),
            dict(missions=[dict(due=100001), dict(due=1, amount=501)]),
        ])
        scenario = Path(__file__).parent / "lua/scenarios/fine_expiry_effects.lua"
        shutil.copyfile(scenario, run_named / "scenario.lua")
        subprocess.run([binary, data, base, run_named, path], check=True, timeout=120)
        eager = shutil.copytree(path, root / "expiry-module-effect")
        script = eager / "scripts/select.lua"
        script.write_text(
            script.read_text().replace("return {run = function()", "").replace(
                "  return nil\nend}", "return {run = function() return nil end}"))
        actual = invoke(binary, data, base, root, [dict(missions=[dict(due=1)])], eager)[0]
        assert actual.get("error"), actual
        print('Fine expiry order, selected legal composition, cadence, default/custom, typed failures, rollback and saved continuation passed')
