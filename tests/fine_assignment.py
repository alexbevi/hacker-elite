# SPDX-License-Identifier: GPL-3.0-or-later
"""Fine assignment, caught-phase order, selected advance policy and rollback."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fine_generation import expected as generated
from security_reset import computer, reference

WORDS=b'amber birch cedar dawn ember'
TARGET='org.hackerelite.base:missions.fine'
OFFENCE='Our system security agents have caught you making unauthorised access to our computer system Caught target é.'


def invoke(binary,data,base,root,cases,pack=None):
    write_json(root/'cases.json',cases)
    command=[str(binary),str(data),str(base),str(root)]+([str(pack)] if pack else [])
    result=subprocess.run(command,text=True,capture_output=True,timeout=180)
    assert result.returncode==0,result.stderr
    assert not result.stderr,result.stderr
    return json.loads(result.stdout)


def verify(test,result,variant='default',terms=None):
    if test.get('fixture_invalid'):
        assert result==dict(fixture_error=True),(test,result)
        return
    before,actual=result['before'],result['actual']
    action=test.get('action',6);direct=test.get('direct',False)
    seed=before['random_state'];reads=0
    target=before['company_world']['computers'][-1]
    passwords={r['fields']['Name']:r['fields']['Password'] for r in target['records']['entries']}
    systems=[[s['enabled'],False] for s in target['security']['systems']]
    def rotate():
        nonlocal seed,reads
        reads+=1
        if test.get('resource_error_at')==reads or test.get('cancel_at')==reads:return False
        c=computer(type=2,address=target['address'],systems=[[1,2,*s] for s in systems],
            accounts=[[r['id'],r['fields']['Name']] for r in target['records']['entries']])
        update=reference([c],seed,words=WORDS,target=0)
        by_id={r['id']:r['fields']['Name'] for r in target['records']['entries']}
        for _,index,value in update['passwords']:passwords[by_id[index]]=value
        for _,index in update['enabled']:systems[index][0]=True
        seed=update['after'];return True
    def failed():
        assert actual.get('error') and actual['reads']==reads,(test,actual,reads)
        if test.get('cancelled') or test.get('cancel_at'):assert actual.get('failure')==4,(test,actual)
    if test.get('cancelled'):failed();return
    warning=not direct and bool(action&2)
    if variant=='skip-response':warning=False
    if warning:
        if test.get('full_inbox'):failed();return
        if not rotate():failed();return
    wanted=[]
    if variant!='skip-response' and (direct or action&4 or variant=='custom-response'):
        if test.get('full') or test.get('exhausted') or test.get('unknown_board'):failed();return
        size=test.get('size',3);quotient=abs(size)//10*(1 if size>=0 else -1)
        amount=test.get('amount',500) if direct else ((quotient+1)*1000+2**31)%2**32-2**31
        due=test.get('due',before['date']+604800) if direct else (before['date']+604800)//86400*86400
        if variant=='custom-response':amount,due=37,123456
        if not 0<due<2**32:failed();return
        captured=copy.deepcopy(before);captured['random_state']=seed
        fine=generated(dict(amount=amount,due=due),captured)
        if fine is None:failed();return
        wanted.append(fine);seed=fine['seed']
    if variant!='skip-response' and not direct and action&4:
        if not rotate():failed();return
    assert not actual.get('error'),(test,actual)
    after=actual['after'];assert actual['reads']==reads and after['random_state']==seed,(test,actual,reads,seed)
    assert after['missions'][:len(before['missions'])]==before['missions']
    assert len(after['missions'])==len(before['missions'])+len(wanted)
    if before['mission_board']:
        assert after['mission_board']['offers']==before['mission_board']['offers']
        assert after['mission_board']['next_mission_id']==before['mission_board']['next_mission_id']+len(wanted)
    for mission,fine in zip(after['missions'][len(before['missions']):],wanted,strict=True):
        value=mission['fine']
        assert mission['id']==before['mission_board']['next_mission_id'] and mission['type']==20
        assert (value['destination']['bank'],value['destination']['number'],value['payer'],value['amount'],value['due_date'])==(fine['bank'],fine['account'],fine['payer'],fine['amount'],fine['due'])
        assert not mission['links'] and not mission.get('codes')
        assert (mission['payment'],mission['payment_status'],mission['difficulty'])==((terms[0],terms[1],0) if variant=='terms' else (0,-1,0))
    if wanted and not direct:assert actual['offences']==[OFFENCE],actual
    assert len(after['messages'])==len(before['messages'])+int(warning)
    rows=after['company_world']['computers'][-1]['records']['entries']
    assert {r['fields']['Name']:r['fields']['Password'] for r in rows}==passwords,(test,rows,passwords)
    assert [[s['enabled'],False] for s in after['company_world']['computers'][-1]['security']['systems']]==systems
    pay=7 if variant=='pay-custom' else None
    if variant=='terms':
        payment,status=terms
        if status==1:pay=(abs(payment)//2)*(1 if payment>=0 else -1)
        elif status==2:pay=payment
    balance=(before['account']['balance']+(pay or 0)+2**31)%2**32-2**31
    assert after['account']['balance']==balance
    assert after['account']['loan']==before['account']['loan']
    assert after['account']['logs'][:len(before['account']['logs'])]==before['account']['logs']
    assert len(after['account']['logs'])==len(before['account']['logs'])+(pay is not None)
    if pay is not None:assert after['account']['logs'][-1]['description']['key']=='org.hackerelite.base:mail.payment.description'


if __name__=='__main__':
    binary,data,base=map(lambda x:Path(x).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he fine assignment é ') as directory:
        root=Path(directory);model=json.loads((base/'manifest.json').read_text())
        source=behavior_script(base, 'missions.fine-assignment').read_text();factory_source=behavior_script(base, 'missions.fine').read_text()
        def pack(name,script,response_script=None,factory=False):
            path=root/name;m=gameplay_pack(path);m['id']='org.example.'+name.lower();m['dependencies']={'org.hackerelite.base':model['version']}
            key='world.caught-response' if response_script is not None else 'missions.fine' if factory else 'missions.fine-assignment'
            declaration=copy.deepcopy(model['behaviors'][key]);declaration['script']='scripts/flow.lua'
            m['requires'].append('caught-response-v3' if response_script is not None else 'fine-mission-v2' if factory else 'fine-assignment-v1')
            m['behaviors']={'rule':declaration};m['replacements']={'org.hackerelite.base:'+key:'rule'}
            if response_script is not None:response_script=response_script.replace('return {respond=function','return {disconnect=function()return nil end,respond=function')
            (path/'scripts/flow.lua').write_text(response_script if response_script is not None else script)
            write_json(path/'manifest.json',m);return path
        cases=[dict(action=action,seed=seed) for action in [0,2,4,6,31] for seed in [1,17,0xffffffff]]
        cases += [dict(action=6,size=size,fixture_invalid=size<0) for size in [-2**31,-20,-19,-10,-9,-1,0,9,10,19,20,21474829,21474830,21474837,42949663,2**31-1]]
        cases += [dict(action=4,date=date) for date in [1,86399,86400,2591999,31103999,2**32-1-604800,2**32-1]]
        cases += [dict(action=action,**{flag:True}) for action in [2,4,6] for flag in ['full','exhausted','unknown_board','no_bank','cancelled','full_inbox','full_logs']]
        cases += [dict(action=6,**{flag:index}) for flag in ['resource_error_at','cancel_at'] for index in [1,2]]
        cases += [dict(action=4,last_id=True),dict(direct=True),dict(direct=True,amount=-2**31,due=1),dict(direct=True,amount=2**31-1,due=2**32-1)]
        for test,result in zip(cases,invoke(binary,data,base,root,cases),strict=True):verify(test,result)
        chosen=[dict(direct=True),dict(action=6)]
        for index,terms in enumerate([(11,1),(-11,1),(11,2),(-11,2),(11,0),(11,-1)]):
            payment,status=terms
            changed=factory_source.replace('.. ".net", 0, -1, 0,',f'.. ".net", {payment}, {status}, 0,')
            selected=pack('fine-terms-'+str(index),changed,factory=True)
            for row,result in zip(chosen,invoke(binary,data,base,root,chosen,selected),strict=True):verify(row,result,'terms',terms)
        pay=pack('fine-pay',source.replace('assign=function(payment, status)','assign=function(payment, status)\n    host.pay(7,"org.hackerelite.base:mail.payment.description")'))
        for row,result in zip(chosen,invoke(binary,data,base,root,chosen,pay),strict=True):verify(row,result,'pay-custom')
        skip=pack('response-skip',None,'return {respond=function()return "prepared" end}')
        row=dict(action=6)
        verify(row,invoke(binary,data,base,root,[row],skip)[0],'skip-response')
        custom_response='return {respond=function()host.fine(37,123456,"org.hackerelite.base:caught.fine.offence");return "prepared" end}'
        custom=pack('response-fine',None,custom_response)
        row=dict(action=0)
        verify(row,invoke(binary,data,base,root,[row],custom)[0],'custom-response')
        scoped=invoke(binary,data,base,root,[dict(action=0,npc=True)],custom)[0]['actual']
        assert scoped.get('error') and scoped['reads']==0,scoped
        repeat=pack('response-repeat',None,custom_response.replace('return "prepared"','host.fine(37,123456,"org.hackerelite.base:caught.fine.offence");return "prepared"'))
        repeated=invoke(binary,data,base,root,[row],repeat)[0]
        before,after=repeated['before'],repeated['actual']['after']
        first=generated(dict(amount=37,due=123456),before)
        staged=copy.deepcopy(before);staged['random_state']=first['seed']
        second=generated(dict(amount=37,due=123456),staged)
        assert after['random_state']==second['seed'] and after['mission_board']['next_mission_id']==before['mission_board']['next_mission_id']+2
        assert [m['id'] for m in after['missions'][len(before['missions']):]]==[before['mission_board']['next_mission_id'],before['mission_board']['next_mission_id']+1]
        factory=pack('fine-factory',factory_source,factory=True)
        for row,result in zip(chosen,invoke(binary,data,base,root,chosen,factory),strict=True):verify(row,result)
        bad=[source.replace('assign=function(payment, status)','assign=function(payment, status)\n    error("fine-assignment-private")'),
             source.replace('assign=function(payment, status)','assign=function(payment, status)\n    host.computer_count()'),
             source.replace('assign=function(payment, status)','assign=function(payment, status)\n    host.pay(7,"org.hackerelite.base:mail.payment.description");error("fine-assignment-private")'),
             source.replace('assign=function(payment, status)','assign=function(payment, status)\n    host.pay(7,"org.hackerelite.base:mail.payment.description");host.pay(1,"org.hackerelite.base:mail.payment.description")')]
        for index,script in enumerate(bad):
            broken=pack('fine-bad-'+str(index),script)
            assert all(row['actual'].get('error') for row in invoke(binary,data,base,root,chosen,broken))
        looping=pack('fine-budget',source.replace('assign=function(payment, status)','assign=function(payment, status)\n    while true do end'))
        assert all(row['actual'].get('failure')==1 for row in invoke(binary,data,base,root,chosen,looping))
        for flag in ['full_logs']:
            assert invoke(binary,data,base,root,[dict(direct=True,**{flag:True})],pay)[0]['actual'].get('error')
        row=dict(direct=True,balance=2**31-1)
        verify(row,invoke(binary,data,base,root,[row],pay)[0],'pay-custom')
        print('Fine assignments, caught warning/fine/code order, signed terms, custom/existing factory, rollback and saved continuation passed')
