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
from gameplay_pack_fixture import gameplay_pack
from security_reset import computer, reference

WORDS = b'amber birch cedar dawn ember'
BODY = ('Our system administrator has informed us that you have been using one of our accounts to gain unauthorised access to our computer systems.\n'
        'We have disconnected your computer from our system and have changed the access codes to this account.  Do not attempt to gain access to our systems again.\n'
        'We will be notifying your employer and the police of this action.  This was a warning - in future, more severe action will be taken.')
SUBJECT = 'You were caught hacking our computer systems'


def oracle(test, variant='default'):
    action, player = test.get('action', 2), test.get('actor', 'person') == 'player'
    seed = test.get('seed', 12345)
    passwords = {name: 'original-'+name for name in ['reader', 'admin', 'readwrite', 'readonly']}
    systems = [[test.get('enabled', False), False], [True, False], [test.get('enabled', False), False]]
    messages, reads = [], 0
    if test.get('cancelled') or test.get('missing_actor') or test.get('missing_target'):
        return dict(error=True, reads=0)
    custom = variant == 'custom'
    rotations = ([False, True, False] if custom else
                 ([True, False] if action & 2 else []) + ([None if player else False] if action & 4 else []))
    for warning in rotations:
        if warning is None:
            return dict(error=True, reads=reads)
        if warning:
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
                position=0 if test.get('pending') and messages else None, reads=reads)


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    native = (base/'scripts/caught_response.lua').read_text()
    warning = 'host.warning("org.example.caught-response:subject","org.example.caught-response:body")'
    scripts = {
        'custom': 'local n=0;return {respond=function() n=n+1;if n~=1 then error("retained VM") end;host.change_codes();'+warning+';host.change_codes();return "prepared" end}',
        'module-host': 'host.warning("org.hackerelite.base:caught.warning.subject","org.hackerelite.base:caught.warning.body")\n'+native,
        'late-error': native.replace('return "prepared"', 'error("response-private-marker")'),
        'budget': native.replace('return "prepared"', 'while true do end'),
        'return': native.replace('return "prepared"', 'return "other"'),
        'subject': native.replace('org.hackerelite.base:caught.warning.subject', 'org.example.caught-response:missing'),
        'scope': 'return {respond=function()host.random(0,1);return "prepared" end}',
        'feature': native, 'schema': native, 'signature': native, 'extra': native,
    }
    for name, script in scripts.items():
        folder=root/name;manifest=gameplay_pack(folder)
        manifest['id']='org.example.caught-response'
        manifest['dependencies']={'org.hackerelite.base': model['version']}
        if name!='feature':manifest['requires'].append('caught-response-v1')
        declaration=copy.deepcopy(model['behaviors']['world.caught-response']);declaration['script']='scripts/flow.lua'
        if name=='schema':declaration['state_schema']=1
        if name=='signature':declaration['exports']['respond']['arguments']=[]
        if name=='extra':declaration['exports']['extra']=copy.deepcopy(declaration['exports']['respond'])
        manifest['behaviors']={'response':declaration};manifest['replacements']={'org.hackerelite.base:world.caught-response':'response'}
        write_json(folder/'manifest.json',manifest)
        write_json(folder/'locales/en.json',{'format_version':1,'locale':'en','messages':{'subject':'Lua warning','body':'Lua response'}})
        (folder/'scripts/flow.lua').write_text(script)
    reset=(base/'scripts/security_reset.lua').read_text()
    for name, script in {
        'reset-custom': reset.replace('reset(i); return nil', 'host.password(i,host.account_index(i,"reader"),"Lua-reset");host.random(7,7);return nil'),
        'reset-error': reset.replace('host.enable_all(i)', 'host.enable_all(i);error("response-private-marker")'),
    }.items():
        folder=root/name;manifest=gameplay_pack(folder);manifest['id']='org.example.caught-reset'
        manifest['requires'].append('security-reset-v3');manifest['dependencies']={'org.hackerelite.base':model['version']}
        declaration=copy.deepcopy(model['behaviors']['world.security-reset']);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'reset':declaration};manifest['replacements']={'org.hackerelite.base:world.security-reset':'reset'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(script)


def invoke(binary, data, base, root, cases, variant='default', mode='vectors', reject_selection=False):
    write_json(root/'cases.json', cases)
    result=subprocess.run([str(binary),str(data),str(base),str(root),variant,mode],capture_output=True,text=True,timeout=180)
    if reject_selection:
        assert result.returncode!=0 and 'incompatible public contract' in result.stderr,(variant,result)
        assert 'response-private' not in result.stderr
        return None
    assert result.returncode==0, (variant,mode,result.stderr)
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
        for test in cases:
            if test["actor"]=="player" and test["action"] & 4 and not any(test.get(flag) for flag in
                ["full","exhausted","cancelled","missing_actor","missing_target","resource_error","cancel_source"]):
                test["unsupported"]=True
        for actual,test in zip(invoke(binary,data,base,root,cases),cases,strict=True):
            assert actual==oracle(test),(test,actual,oracle(test))
        selected=[dict(action=action,actor=actor) for action,actor in itertools.product([0,2,4,6,31],['player','person','mailbox'])]
        selected += [dict(action=2,actor='person',**{flag:True}) for flag in ['full','unknown','resource_error']]
        for variant in ['custom','reset-custom']:
            for actual,test in zip(invoke(binary,data,base,root,selected,variant),selected,strict=True):
                assert actual==oracle(test,variant),(variant,test,actual,oracle(test,variant))
        bad=dict(action=6,actor='person')
        for variant,reads in {'module-host':0,'late-error':2,'budget':2,'return':2,'subject':0,'scope':0,
                              'feature':0,'schema':0,'reset-error':1}.items():
            assert invoke(binary,data,base,root,[bad],variant)==[dict(error=True,reads=reads)],variant
        for variant in ['signature','extra']:
            invoke(binary,data,base,root,[bad],variant,reject_selection=True)
        for variant,test in [('default',dict(action=6,actor='person',pending=True)),
                             ('custom',dict(action=31,actor='mailbox')),
                             ('reset-custom',dict(action=6,actor='mailbox'))]:
            invoke(binary,data,base,root,[test],variant,'save')
            folder=root/(variant+'-saved')
            saved={str(p.relative_to(folder)):(p.read_bytes(),p.stat().st_mtime_ns) for p in folder.rglob('*') if p.is_file()}
            assert saved
            invoke(binary,data,base,root,[test],variant,'restart')
            assert saved=={str(p.relative_to(folder)):(p.read_bytes(),p.stat().st_mtime_ns) for p in folder.rglob('*') if p.is_file()}
        print('Native/default and custom caught warnings, scoped code changes, atomic failures and fresh-process continuation passed')
