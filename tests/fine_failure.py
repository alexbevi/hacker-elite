# SPDX-License-Identifier: GPL-3.0-or-later
"""Native unpaid-fine requests, signed terms, warning ownership and saved execution."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

MAX=2**32-1
TARGET='org.hackerelite.base:missions.fine-failure'


def oracle(test,variant='default'):
    if test.get('cancelled'):return dict(error=True,failure=4)
    if test.get('actor')=='missing' or test.get('unknown_queue'):return dict(error=True)
    if variant=='omit':return []
    player=test.get('actor','person')=='player'
    now,amount=test.get('now',100),test.get('amount',1500)
    if variant=='default' and player and test.get('unknown_gateway'):return dict(error=True,failure=0)
    if variant=='default':
        date,warning=now+10800,now+10680
        years=(abs(amount)//1000)*(-1 if amount<0 else 1)
        text=f'For refusing to pay a {amount}c fine.\n'+('' if player else f'Send to jail for {years} years.\n')
        kind='gateway-seizure' if player else 'arrest'
    else:
        date=warning=now+7;kind='arrest';text=f'Lua {amount+3}/7'
    if date>MAX or warning>MAX or test.get('capacity',1)>254 or test.get('last_sequence'):
        return dict(error=True,failure=0)
    name={'player':'PLAYER','person':'Saved owner é','mailbox':'internal@Fixture Company.net'}[test.get('actor','person')]
    terminal=dict(kind=kind,date=date,sequence=2 if variant=='custom' else 3,name=name,reason=text,
        wrapped=None,address=None,gateway=test.get('gateway',-2**31) if kind=='gateway-seizure' else None)
    wrapped=dict(terminal,kind=kind+'-warning',date=warning,sequence=3 if variant=='custom' else 2,wrapped=date)
    # The native default allocates warning first; custom inserts terminal first.
    offset=test.get('capacity',1)-1
    terminal['sequence']+=offset;wrapped['sequence']+=offset
    return sorted([terminal,wrapped],key=lambda e:(e['date'],e['sequence']))


def invoke(binary,data,base,root,cases,replacement=None,mode=None,reject=None):
    write_json(root/'cases.json',cases)
    command=[str(binary),str(data),str(base),str(root)]
    if replacement or mode:command.append(str(replacement) if replacement else '-')
    if mode:command.append(mode)
    result=subprocess.run(command,capture_output=True,text=True,timeout=180)
    assert 'fine-private' not in result.stdout+result.stderr,result
    if reject:
        assert result.returncode!=0 and reject in result.stderr,result
        return
    assert result.returncode==0 and not result.stdout and not result.stderr,(cases,result)
    return None if mode else json.loads((root/'observed.json').read_text())


if __name__=='__main__':
    binary,data,base=[Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he fine consequences ') as folder:
        root=Path(folder);model=json.loads((base/'manifest.json').read_text());native=behavior_script(base, 'missions.fine-failure').read_text()
        def pack(name,script,edit=None):
            path=root/name;manifest=gameplay_pack(path);manifest['id']='org.example.fine-failure'
            manifest['requires']+=['fine-failure-v1','messageformat-v1']
            manifest['dependencies']={'org.hackerelite.base':model['version']}
            declaration=copy.deepcopy(model['behaviors']['missions.fine-failure']);declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'fine':declaration};manifest['replacements']={TARGET:'fine'}
            if edit:edit(manifest)
            write_json(path/'manifest.json',manifest);(path/'scripts/flow.lua').write_text(script)
            write_json(path/'locales/en.json',{'format_version':1,'locale':'en','messages':{
                'reason':{'format':'icu-mf1','text':'Lua {amount,number,::precision-integer group-off}/{years,number,::precision-integer group-off}',
                          'arguments':{'amount':'integer','years':'integer'}}}})
            return path
        cases=[dict(now=now,amount=amount,actor=actor,agent=agent) for now,amount,(actor,agent) in itertools.product(
            [1,100,MAX-10800,MAX-10680,MAX],[-2**31,-1001,-1000,-999,-1,0,1,999,1000,1999,2**31-1],
            [('player',False),('person',False),('person',True),('mailbox',False)])]
        cases += [dict(actor=actor,**{flag:True}) for actor,flag in itertools.product(
            ['player','person','mailbox'],['unknown_gateway','cancelled','last_sequence','unknown_queue'])]
        cases += [dict(actor='missing'),dict(actor='player',gateway=2**31-1)]
        cases += [dict(actor='person',capacity=count) for count in [253,254,255,256]]
        for actual,test in zip(invoke(binary,data,base,root,cases),cases,strict=True):
            assert actual==oracle(test),(test,actual,oracle(test))
        custom=pack('custom','local calls=0;return {schedule=function(now,amount,player)calls=calls+1;if calls~=1 then error("retained")end;'
            'local e=host.arrest(now+7,amount+3,7,"org.example.fine-failure:reason");host.schedule(e);host.warning(e,now+7);return nil end}')
        selected=[dict(actor=actor,unknown_gateway=True,amount=amount) for actor,amount in itertools.product(
            ['player','person','mailbox'],[-1001,0,1500])]
        for actual,test in zip(invoke(binary,data,base,root,selected,custom),selected,strict=True):
            assert actual==oracle(test,'custom'),(test,actual,oracle(test,'custom'))
        omitted=pack('omit','return {schedule=function()return nil end}')
        assert invoke(binary,data,base,root,[dict(actor='player',unknown_gateway=True,capacity=256)],omitted)==[[]]
        scripts={
            'load':'host.arrest(1,1,1,"org.hackerelite.base:missions.fine-failure.person.reason");'+native,
            'late':native.replace('return nil','error("fine-private-error")'),
            'scope':'return {schedule=function()host.destination_known();return nil end}',
            'bad-handle':'return {schedule=function()host.warning(-1,1);return nil end}',
            'duplicate':native.replace('host.schedule(event)','host.schedule(event);host.schedule(event)'),
            'duplicate-warning':native.replace('host.warning(event, now + 178 * 60)','host.warning(event, now + 178 * 60);host.warning(event, now + 178 * 60)'),
            'bad-amount':native.replace('host.arrest(terminal, amount, years,','host.arrest(terminal, 2147483648, years,'),
            'bad-years':native.replace('host.arrest(terminal, amount, years,','host.arrest(terminal, amount, -2147483649,'),
            'bad-date':native.replace('local terminal = now + 180 * 60','local terminal = 0'),
            'wrong-return':native.replace('return nil','return "paid"'),
            'instructions':'return {schedule=function()while true do end end}',
            'heap':'return {schedule=function()local x=string.rep("x",16000000)end}',
            'host-calls':native}
        for name,script in scripts.items():
            replacement=pack(name,script,lambda m:m['behaviors']['fine']['limits'].update(host_calls=1) if name=='host-calls' else None)
            actual=invoke(binary,data,base,root,[{}],replacement)[0]
            expected=dict(error=True) if name=='wrong-return' else dict(error=True,failure={'instructions':1,'heap':2,'host-calls':3}.get(name,0))
            assert actual==expected,(name,actual)
        for name in ['feature','schema','signature','extra']:
            def edit(manifest):
                declaration=manifest['behaviors']['fine']
                if name=='feature':manifest['requires'].remove('fine-failure-v1')
                if name=='schema':declaration['state_schema']=1
                if name=='signature':declaration['exports']['schedule']['arguments']=[]
                if name=='extra':declaration['exports']['extra']=copy.deepcopy(declaration['exports']['schedule'])
            replacement=pack(name,native,edit)
            if name in ['signature','extra']:invoke(binary,data,base,root,[{}],replacement,reject='incompatible public contract')
            else:assert invoke(binary,data,base,root,[{}],replacement)==[dict(error=True)],name
        invoke(binary,data,base,root,[{}],mode='save')
        reselected=pack('reselected','error("fine-private-should-not-run")')
        invoke(binary,data,base,root,[{}],reselected,mode='restart')
        print(f'{len(cases)} native fine request vectors, custom timing/terms/order, rollback, limits and saved NPC execution passed')
