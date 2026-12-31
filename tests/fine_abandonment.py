# SPDX-License-Identifier: GPL-3.0-or-later
"""Explicit fine failure stays distinct from daily expiry and ordinary failure."""
import copy
import json
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

binary,data,base=map(lambda value:Path(value).resolve(),sys.argv[1:4])
model=json.loads((base/'manifest.json').read_text())
selected_mail = behavior_script(base, 'world.mail').read_text()
selection = 'host.select_fine_followup(0, "missions.fine-failure")'
mail = selected_mail.replace(selection, 'host.refuse_fine(0)')
failure = behavior_script(base, 'missions.fine-failure').read_text()
BODY='You have chosen not to pay a fine. As such, legal proceedings will begin against you shortly.\n\nYou are advised to seek legal assistance.'


def invoke(root,name,cases,replacements=None,feature='world-mail-v11', *, alternate_followup=False, **limits):
    home=root/name;home.mkdir();write_json(home/'cases.json',cases)
    command=[str(binary),str(data),str(base),str(home)]
    if replacements:
        pack=home/'pack';manifest=gameplay_pack(pack);manifest['id']='org.example.'+name
        manifest['dependencies']={'hacker-elite':model['version']};manifest['requires']+=[feature,'fine-failure-v1']
        manifest['behaviors']={};manifest['replacements']={}
        if 'missions.fine-followup-compatibility' in replacements:
            manifest['requires'].append('fine-followup-rule-selector-v1')
        if alternate_followup:
            manifest['id'] = 'org.example.fine-dispatch'
            manifest['requires'].append('messageformat-v1')
            fixture = Path(__file__).parent / 'fixtures/fine-followup'
            declaration = copy.deepcopy(model['behaviors']['missions.fine-failure'])
            declaration['script'] = 'scripts/alternate-fine-followup.lua'
            manifest['behaviors']['missions.alternate-followup'] = declaration
            shutil.copyfile(fixture / 'rule.lua', pack / declaration['script'])
            shutil.copyfile(fixture / 'en.json', pack / 'locales/en.json')
            shutil.copyfile(Path(__file__).parent / 'lua/scenarios/fine_abandonment.lua', home / 'scenario.lua')
        for key,source in replacements.items():
            declaration = copy.deepcopy(model['behaviors'][key])
            declaration['script'] = 'scripts/' + key + '.lua'
            if limits:
                declaration.setdefault('limits', {}).update(limits)
            manifest['behaviors'][key]=declaration;manifest['replacements']['hacker-elite:'+key]=key
            (pack/declaration['script']).write_text(source)
        write_json(pack/'manifest.json',manifest);command.append(str(pack))
    result=subprocess.run(command,text=True,capture_output=True,timeout=180)
    assert result.returncode==0,result.stderr
    assert 'fine-abandon-private' not in result.stdout+result.stderr
    values=json.loads(result.stdout)
    published=sum(not item.get('error') and not item.get('stale') and not test.get('ordinary',False)
                  for test,item in zip(cases,values,strict=True))
    assert result.stderr.count('Fine abandonment published id=')==published,result.stderr
    return values


with tempfile.TemporaryDirectory(prefix='he fine abandonment ') as temporary:
    root=Path(temporary)
    vectors=[(0,0,10,0,0,1),(1,1,10,1,1,1),(2,1000,10,1000,2,1),(3,6,1,4,2,2),
             (3,6,0,6,3,1),(3,6,50,2,2,2),(4,16,1,14,3,2),(3,100,1,98,7,2),(3,62,1,60,6,3)]
    cases=[dict(rank=rank,score=score,difficulty=difficulty,amount=amount,reload=True)
           for rank,score,difficulty,_,_,_ in vectors for amount in [-2147483648,0,2147483647]]
    actual=invoke(root,'default',cases)
    for index,(case,result) in enumerate(zip(cases,actual,strict=True)):
        rank,score,difficulty,expected,level,count=vectors[index//3]
        assert not result.get('error'),(case,result)
        assert (result['score'],result['rank'],result['credit'])==(expected,level,16),(case,result)
        assert len(result['subjects'])==count and result['subjects'][-1]=='Failure to pay fine',result
        assert result['sender']=='Uplink' and result['body']==BODY,result
        assert result['events']==[dict(kind=kind,offset=offset,gateway=0,name='PLAYER',amount=case['amount'])
            for kind,offset in [('gateway-seizure-warning',10680),('gateway-seizure',10800)]],result
        if count>1:assert result['subjects'][0]==('Information for Skilled Agents' if count==3 else 'Congratulations' if level>rank else 'Uplink WARNING'),result
    errors=[dict(**{flag:True}) for flag in ['unknown_gateway','no_schedule','full_queue','full_inbox','last_sequence','last_message','cancelled']]
    assert all(result.get('error') for result in invoke(root,'bounds',errors))
    assert invoke(root,'stale',[dict(stale=True)])==[dict(stale=True)]
    ordinary_result=invoke(root,'ordinary',[dict(ordinary=True)])[0]
    assert not ordinary_result.get('error') and ordinary_result['events']==[] and ordinary_result['subjects'][-1]=='Mission FAILED',ordinary_result
    omit=mail.replace('host.refuse_fine(0)','')
    omitted=invoke(root,'parent-omit',[dict(unknown_gateway=True,no_schedule=True)],{'world.mail':omit})[0]
    assert not omitted.get('error') and omitted['events']==[] and omitted['body']==BODY,omitted
    assert invoke(root,'old-feature',[{}],{'world.mail':omit},feature='world-mail-v10')[0].get('error')
    ordinary=mail.replace('local kind = host.mission(0, "type")','local kind = host.mission(0, "type");host.refuse_fine(0)')
    assert invoke(root,'ordinary-scope',[dict(ordinary=True)],{'world.mail':ordinary})[0].get('error')
    child_omit=invoke(root,'child-omit',[dict(unknown_gateway=True)],{'missions.fine-failure':'return {schedule=function() return nil end}'})[0]
    assert not child_omit.get('error') and child_omit['events']==[],child_omit
    legacy = invoke(root, 'legacy-followup', [{}], {'world.mail': mail})[0]
    assert [event['offset'] for event in legacy['events']] == [10680, 10800], legacy
    followup = selected_mail.replace(selection,
        'host.select_fine_followup(0, "org.example.fine-dispatch:missions.alternate-followup")')
    followup_cases = [
        dict(rank=3, score=6, difficulty=1, amount=501, reload=True),
        dict(rank=3, score=6, difficulty=1, amount=999),
    ]
    named = invoke(root, 'named-followup', followup_cases, {'world.mail': followup},
                   feature='world-mail-v21', alternate_followup=True)
    selector = 'missions.fine-followup-compatibility'
    compatibility = invoke(root, 'compatibility-followup', followup_cases, {
        'world.mail': mail,
        selector: 'return {select=function() host.bind("org.example.fine-dispatch:missions.alternate-followup"); return nil end}',
    }, alternate_followup=True)
    assert compatibility == named, (compatibility, named)
    rejected_selector = {selector: 'return {select=function() error("fine-abandon-private") end}'}
    assert invoke(root, 'unused-selector', [dict(unknown_gateway=True, no_schedule=True)],
                  {'world.mail': omit} | rejected_selector) == [omitted]
    assert invoke(root, 'failed-selector', [{}], {'world.mail': mail} | rejected_selector)[0].get('error')
    for name,script in [('duplicate',mail.replace('host.refuse_fine(0)','host.refuse_fine(0);host.refuse_fine(0)')),
                        ('index',mail.replace('host.refuse_fine(0)','host.refuse_fine(-1)')),
                        ('late',mail.replace('host.refuse_fine(0)','host.refuse_fine(0);error("private")')),
                        ('unsupported',mail.replace('host.failure(0)\n  return "processed"','host.failure(0)\n  return "unsupported"'))]:
        assert invoke(root,name,[{}],{'world.mail':script})[0].get('error'),name
    limit=mail.replace('host.refuse_fine(0)','host.refuse_fine(0);while true do end')
    assert invoke(root,'parent-limit',[{}],{'world.mail':limit})[0].get('failure')==1
    limit=failure.replace('local terminal','while true do end;local terminal')
    assert invoke(root,'child-limit',[{}],{'missions.fine-failure':limit})[0].get('failure')==1
    print('Fine failure score guards, notices, legal requests, publication, saved replay, default/custom outcomes and rollback passed')
