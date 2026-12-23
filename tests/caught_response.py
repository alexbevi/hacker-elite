# SPDX-License-Identifier: GPL-3.0-or-later
"""Caught warning delivery, native direct code order and atomic candidate failures."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from security_reset import computer, reference

WORDS = b'amber birch cedar dawn ember'
BODY = ('Our system administrator has informed us that you have been using one of our accounts to gain unauthorised access to our computer systems.\n'
        'We have disconnected your computer from our system and have changed the access codes to this account.  Do not attempt to gain access to our systems again.\n'
        'We will be notifying your employer and the police of this action.  This was a warning - in future, more severe action will be taken.')
SUBJECT = 'You were caught hacking our computer systems'


def oracle(test, facts, variant='default'):
    action, player = test.get('action', 2), test.get('actor', 'person') == 'player'
    seed = test.get('seed', 12345)
    passwords = {name: 'original-'+name for name in ['reader', 'admin', 'readwrite', 'readonly']}
    systems = [[test.get('enabled', False), False], [True, False], [test.get('enabled', False), False]]
    messages, reads, fines = [], 0, []
    next_id = 2**32-1 if test.get('last_identity') else facts['next']
    if test.get('cancelled') or test.get('missing_actor') or test.get('missing_target'):
        return dict(error=True, reads=0)
    custom = variant == 'custom'
    operations = (['codes', 'warning'] + (['fine'] if player else []) + ['codes'] if custom else
                 (['warning', 'codes'] if action & 2 else []) + ((['fine'] if player else []) + ['codes'] if action & 4 else []))
    if variant=='fine-repeat':operations=['fine','fine']
    for operation in operations:
        if operation=='fine':
            now=test.get('now',facts['date'])
            amount=321 if custom else ((((test.get('size',3)//10+1)*1000)+2**31)%2**32)-2**31
            due=now+123 if custom else (now+604800)//86400*86400
            if variant=='fine-repeat':amount=len(fines)+1;due=now+len(fines)+1
            if test.get('full_missions') or test.get('mission_exhausted') or next_id>=2**32 or test.get('no_banks') or test.get('empty_bank') or not 0<due<2**32:
                return dict(error=True,reads=reads)
            def draw(low,high):
                nonlocal seed
                seed ^= seed >> 13
                seed ^= (seed << 21) & 0xffffffff
                seed ^= seed >> 11
                return low+((seed*0xDEADBF03)&0xffffffff)%(high-low+1)
            bank=draw(0,1)
            account=([50,3,6] if bank==0 else [facts['current_account']])[draw(0,2 if bank==0 else 0)]
            draw(0,95);draw(0,59)
            if variant=='fine-custom':amount+=17;due+=60
            fines.append(dict(id=next_id,bank='10.20.30.41' if bank==0 else facts['current_bank'],account=account,
                amount=amount,due=due,payer='Agent',offence='Lua offence Caught target' if custom else
                'Our system security agents have caught you making unauthorised access to our computer system Caught target.',
                offence_behavior='org.hackerelite.base:world.caught-response',offence_key='org.example.caught-response:offence' if custom else
                'org.hackerelite.base:caught.fine.offence',payment=11 if variant=='fine-advance' else 0,payment_status=2 if variant=='fine-advance' else -1,difficulty=0))
            next_id+=1
            continue
        if operation=='warning':
            if test.get('full') or test.get('exhausted') or test.get('unknown'):
                return dict(error=True, reads=reads)
            messages.append(dict(from_='Fixture Company', subject='Lua warning' if custom else SUBJECT,
                                 body='Lua response' if custom else BODY))
            continue
        if variant == 'reset-custom':
            seed ^= seed >> 13
            seed ^= (seed << 21) & 0xffffffff
            seed ^= seed >> 11
            passwords['reader'] = 'Lua-reset'
            continue
        kind = test.get('type', 2)
        if kind in [2, 4] or (kind == 0 and test.get('database')):
            reads += 1
            if test.get('resource_error') or test.get('cancel_source'):
                return dict(error=True, reads=reads)
        c = computer(type=kind, address='10.20.30.99', role='criminal' if test.get('database') else '',
                     systems=[[i+1, 1, enabled, bypassed] for i, (enabled, bypassed) in enumerate(systems)],
                     accounts=[[i+1, name] for i, name in enumerate(['reader', 'admin', 'readwrite', 'readonly'])])
        outcome = reference([c], seed, words=WORDS, target=0)
        for _, record, password in outcome['passwords']:
            passwords[['reader', 'admin', 'readwrite', 'readonly'][record-1]] = password
        for _, system in outcome['enabled']:
            systems[system][0] = True
        seed = outcome['after']
    for message in messages:
        message['from'] = message.pop('from_')
    return dict(passwords=passwords, systems=systems, seed=seed, messages=messages,
                position=0 if test.get('pending') and messages else None, reads=reads,fines=fines,next=next_id)


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    native = behavior_script(base, 'world.caught-response').read_text()
    warning = 'host.warning("org.example.caught-response:subject","org.example.caught-response:body")'
    scripts = {
        'custom': 'local n=0;return {respond=function(action,player,now) n=n+1;if n~=1 then error("retained VM") end;host.change_codes();'+warning+';if player then host.fine(321,now+123,"org.example.caught-response:offence") end;host.change_codes();return "prepared" end}',
        'module-host': 'host.warning("org.hackerelite.base:caught.warning.subject","org.hackerelite.base:caught.warning.body")\n'+native,
        'late-error': native.replace('return "prepared"', 'error("response-private-marker")'),
        'budget': native.replace('return "prepared"', 'while true do end'),
        'return': native.replace('return "prepared"', 'return "other"'),
        'subject': native.replace('org.hackerelite.base:caught.warning.subject', 'org.example.caught-response:missing'),
        'scope': 'return {respond=function()host.random(0,1);return "prepared" end}',
        'fine-scope': 'return {respond=function()host.fine(1,1,"org.hackerelite.base:caught.fine.offence");return "prepared" end}',
        'fine-amount': native.replace('host.fine(amount, due,', 'host.fine(2147483648, due,'),
        'fine-date': native.replace('host.fine(amount, due,', 'host.fine(amount, 0,'),
        'fine-key': native.replace('org.hackerelite.base:caught.fine.offence','org.example.caught-response:missing'),
        'fine-long': native.replace('org.hackerelite.base:caught.fine.offence','org.example.caught-response:long'),
        'fine-repeat':'return {respond=function(action,player,now)host.fine(1,now+1,"org.hackerelite.base:caught.fine.offence");host.fine(2,now+2,"org.hackerelite.base:caught.fine.offence");return "prepared" end}',
        'feature': native, 'retired': native, 'schema': native, 'signature': native, 'extra': native,
    }
    for name, script in scripts.items():
        folder=root/name;manifest=gameplay_pack(folder)
        manifest['id']='org.example.caught-response'
        manifest['dependencies']={'org.hackerelite.base': model['version']}
        manifest['requires'].append('messageformat-v1')
        if name!='feature':manifest['requires'].append('caught-response-v2' if name=='retired' else 'caught-response-v3')
        declaration=copy.deepcopy(model['behaviors']['world.caught-response']);declaration['script']='scripts/flow.lua'
        if name=='schema':declaration['state_schema']=1
        if name=='signature':declaration['exports']['respond']['arguments']=[]
        if name=='extra':declaration['exports']['extra']=copy.deepcopy(declaration['exports']['respond'])
        manifest['behaviors']={'response':declaration};manifest['replacements']={'org.hackerelite.base:world.caught-response':'response'}
        write_json(folder/'manifest.json',manifest)
        write_json(folder/'locales/en.json',{'format_version':1,'locale':'en','messages':{'subject':'Lua warning','body':'Lua response',
            'offence':{'format':'icu-mf1','text':'Lua offence {computer}','arguments':{'computer':'string'}},
            'long':{'format':'icu-mf1','text':'x'*192+'{computer}','arguments':{'computer':'string'}}}})
        script=script.replace('return {respond=function','return {disconnect=function()return nil end,respond=function')
        (folder/'scripts/flow.lua').write_text(script)
    reset=behavior_script(base, 'world.security-reset').read_text()
    for name, script in {
        'reset-custom': reset.replace('reset(i); return nil', 'host.password(i,host.account_index(i,"reader"),"Lua-reset");host.random(7,7);return nil'),
        'reset-error': reset.replace('host.enable_all(i)', 'host.enable_all(i);error("response-private-marker")'),
    }.items():
        folder=root/name;manifest=gameplay_pack(folder);manifest['id']='org.example.caught-reset'
        manifest['requires'].append('security-reset-v3');manifest['dependencies']={'org.hackerelite.base':model['version']}
        declaration=copy.deepcopy(model['behaviors']['world.security-reset']);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'reset':declaration};manifest['replacements']={'org.hackerelite.base:world.security-reset':'reset'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(script)
    fine=behavior_script(base, 'missions.fine').read_text()
    for name,script in {
        'fine-custom':fine,
        'fine-error':'return {generate=function()error("response-private-marker")end}',
        'fine-heap':'return {generate=function()local x=string.rep("x",16000000)end}',
        'fine-instructions':'return {generate=function()while true do end end}',
        'fine-advance':fine.replace('.net", 0, -1, 0,','.net", 11, 2, 0,'),
    }.items():
        folder=root/name;manifest=gameplay_pack(folder);manifest['id']='org.example.caught-fine'
        manifest['requires'].append('fine-mission-v2');manifest['dependencies']={'org.hackerelite.base':model['version']}
        declaration=copy.deepcopy(model['behaviors']['missions.fine']);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'fine':declaration};manifest['replacements']={'org.hackerelite.base:missions.fine':'fine'}
        if name=='fine-custom':script='local f=(function() '+fine+' end)();return {generate=function(amount,due,payer)return f.generate(amount+17,due+60,payer)end}'
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(script)


def invoke(binary, data, base, root, cases, variant='default', mode='vectors', reject_selection=False, extra=None):
    write_json(root/'cases.json', cases)
    command=[str(binary),str(data),str(base),str(root),variant,mode]
    if extra:command.append(str(root/extra))
    result=subprocess.run(command,capture_output=True,text=True,timeout=180)
    if reject_selection:
        assert result.returncode!=0 and 'incompatible public contract' in result.stderr,(variant,result)
        assert 'response-private' not in result.stderr
        return None
    assert result.returncode==0, (variant,mode,cases,result.stderr)
    assert not result.stdout and not result.stderr,result
    return json.loads((root/'observed.json').read_text()) if mode=='vectors' else None


if __name__=='__main__':
    binary,data,base=[Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he caught response ') as directory:
        root=Path(directory);fixtures(root,base)
        cases=[dict(action=action,actor=actor,agent=agent) for action,(actor,agent) in itertools.product(
            range(32), [('player',False),('person',False),('person',True),('mailbox',False)])]
        cases += [dict(action=action,actor=actor,type=kind,database=database,seed=seed,offline=True,enabled=True)
                  for action,actor,(kind,database),seed in itertools.product([2,4,6],['player','person','mailbox'],
                      [(0,False),(0,True),(4,False),(8,False)],[1,0xffffffff])]
        cases += [dict(action=action,actor=actor,**{flag:True}) for flag,action,actor in itertools.product(
            ['full','exhausted','cancelled','missing_actor','missing_target','resource_error','cancel_source'],[0,2,4,6],['player','person'])]
        cases += [dict(action=action,actor=actor,unknown=True) for action,actor in itertools.product([0,2,4,6],['person','mailbox'])]
        cases += [dict(action=action,actor=actor,pending=True) for action,actor in itertools.product([0,2,6],['person','mailbox'])]
        cases += [dict(action=action,actor='player',size=size,now=now,seed=seed) for action,size,now,seed in itertools.product(
            [4,6],[0,9,10,99,2**31-1],[86400,86401,2591999,31103999,2**32-604800-1,2**32-1],[1,17])]
        cases += [dict(action=action,actor='player',**{flag:True}) for action,flag in itertools.product(
            [4,6],['no_banks','empty_bank','full_missions','mission_exhausted','last_identity'])]
        values=invoke(binary,data,base,root,cases);facts=json.loads((root/'facts.json').read_text())
        for actual,test in zip(values,cases,strict=True):
            assert actual==oracle(test,facts),(test,actual,oracle(test,facts))
        selected=[dict(action=action,actor=actor) for action,actor in itertools.product([0,2,4,6,31],['player','person','mailbox'])]
        selected += [dict(action=2,actor='person',**{flag:True}) for flag in ['full','unknown','resource_error']]
        for variant in ['custom','reset-custom','fine-custom']:
            for actual,test in zip(invoke(binary,data,base,root,selected,variant),selected,strict=True):
                assert actual==oracle(test,facts,variant),(variant,test,actual,oracle(test,facts,variant))
        bad=dict(action=6,actor='person')
        for variant,reads in {'module-host':0,'late-error':2,'budget':2,'return':2,'subject':0,'scope':0,
                              'feature':0,'schema':0,'reset-error':1}.items():
            assert invoke(binary,data,base,root,[bad],variant)==[dict(error=True,reads=reads)],variant
        for variant in ['signature','extra']:
            invoke(binary,data,base,root,[bad],variant,reject_selection=True)
        rejected=subprocess.run([str(binary),str(data),str(base),str(root),'retired','vectors'],capture_output=True,text=True,timeout=180)
        assert rejected.returncode!=0 and "unsupported or duplicate required feature 'caught-response-v2'" in rejected.stderr,rejected
        for variant,reads in {'fine-scope':0,'fine-amount':1,'fine-date':1,'fine-key':1,'fine-long':1,'fine-error':1,
                              'fine-instructions':1,'fine-heap':1}.items():
            case=dict(action=6,actor='person' if variant=='fine-scope' else 'player')
            if variant=='fine-instructions':case['failure']=1
            if variant=='fine-heap':case['failure']=2
            assert invoke(binary,data,base,root,[case],variant)==[dict(error=True,reads=reads)],variant
        case=dict(action=6,actor='player',advance=11)
        assert invoke(binary,data,base,root,[case],'fine-advance')==[oracle(case,facts,'fine-advance')]
        for variant in ['late-error','budget','return']:
            assert invoke(binary,data,base,root,[dict(action=6,actor='player')],variant)==[dict(error=True,reads=2)],variant
        repeat=[dict(action=0,actor='player'),dict(action=0,actor='player',last_identity=True)]
        for actual,test in zip(invoke(binary,data,base,root,repeat,'fine-repeat'),repeat,strict=True):
            assert actual==oracle(test,facts,'fine-repeat'),(test,actual,oracle(test,facts,'fine-repeat'))
        for variant,test in [('default',dict(action=6,actor='person',pending=True)),
                             ('custom',dict(action=31,actor='mailbox')),
                             ('reset-custom',dict(action=6,actor='mailbox')),
                             ('default',dict(action=6,actor='player',size=99)),
                             ('custom',dict(action=0,actor='player')),
                             ('fine-custom',dict(action=6,actor='player'))]:
            invoke(binary,data,base,root,[test],variant,'save')
            folder=root/(variant+'-'+test['actor']+'-saved')
            saved={str(p.relative_to(folder)):(p.read_bytes(),p.stat().st_mtime_ns) for p in folder.rglob('*') if p.is_file()}
            assert saved
            invoke(binary,data,base,root,[test],variant,'restart')
            assert saved=={str(p.relative_to(folder)):(p.read_bytes(),p.stat().st_mtime_ns) for p in folder.rglob('*') if p.is_file()}
            if test['actor']=='player':
                captured=root/(variant+'-expected.bin');previous=(captured.read_bytes(),captured.stat().st_mtime_ns)
                invoke(binary,data,base,root,[dict(candidate=captured.name)],'fine-error','inspect',extra='custom' if variant=='custom' else None)
                assert previous==(captured.read_bytes(),captured.stat().st_mtime_ns)
        print('Native/default and custom caught warnings, scoped code changes, atomic failures and fresh-process continuation passed')
