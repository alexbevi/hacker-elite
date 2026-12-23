# SPDX-License-Identifier: GPL-3.0-or-later
"""Native attempt/settlement vectors across raw, current and additional accounts."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def signed(n): return (n+2**31)%2**32-2**31


def expected(case,policy='default'):
    player=case.get('player',True);source=case.get('source',0);destination=case.get('destination',1)
    amount=case.get('amount',17);balances=case.get('balances',[1000,2000,3000])
    if case.get('cancelled') or (player and policy in ['admission-error','admission-budget','settlement-error']): return dict(outcome='error')
    if player and policy not in ['decline','force'] and (case.get('unknown_world') or case.get('unknown_links')): return dict(outcome='error')
    scheduled=player and (policy=='force' or (policy!='decline' and source==0 and destination!=0 and not case.get('padded_destination')))
    if case.get('full_queue') and scheduled: return dict(outcome='error')
    known=not (case.get('padded_source') or case.get('padded_destination') or case.get('missing_source') or case.get('unknown_world'))
    if policy=='unsupported' or case.get('unknown_world'): outcome='unsupported'
    elif policy=='refused': outcome='refused'
    elif policy=='allow':
        if not known: return dict(outcome='error')
        outcome='transferred'
    else: outcome='transferred' if known and amount>0 and balances[source]>=amount else 'refused'
    slots=case.get('current_slots',4096 if case.get('full_current') else 0)
    if outcome=='transferred' and slots+(source==1)+(destination==1)>4096: return dict(outcome='error')
    if outcome=='unsupported': scheduled=False
    result=dict(outcome=outcome,candidate=outcome=='transferred' or scheduled,scheduled=scheduled)
    if scheduled: result['deadline_delta']=5 if policy=='force' else 120
    if result['candidate']:
        values=balances.copy()
        if outcome=='transferred':
            values[source]=signed(values[source]-amount);values[destination]=signed(values[destination]+amount)
        result['balances']=[values[source],values[destination]]
    return result


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4]);model=json.loads((base/'manifest.json').read_text())
    with tempfile.TemporaryDirectory(prefix='he player bank attempt ') as directory:
        root=Path(directory)
        def check(cases,policy='default',pack=None):
            write_json(root/'cases.json',cases)
            command=[str(binary),str(data),str(base),str(root)]
            if pack:command.append(str(pack))
            result=subprocess.run(command,capture_output=True,text=True,timeout=180)
            assert result.returncode==0 and not result.stdout and not result.stderr,result
            observed=json.loads((root/'observed.json').read_text())
            for case,actual in zip(cases,observed,strict=True):
                assert {k:v for k,v in actual.items() if k!='failure'}==expected(case,policy),(policy,case,actual,expected(case,policy))
            return observed
        matrix=[dict(source=s,destination=d,player=p,amount=a) for s,d,p,a in itertools.product(
            range(3),range(3),[False,True],[-1,0,1,999,2001,2**31-1])]
        edges=[dict(padded_source=True),dict(padded_destination=True),dict(missing_source=True),
            dict(alias_actor=True,player=False),dict(full_queue=True),dict(full_queue=True,amount=0),
            dict(full_queue=True,source=1,destination=0),dict(full_current=True),
            dict(full_current=True,amount=0),dict(full_current=True,source=1,destination=1),
            dict(current_slots=4095,source=1,destination=1),dict(current_slots=4095),
            dict(unknown_links=True,extra=False),dict(unknown_world=True),dict(unknown_world=True,player=False),dict(cancelled=True)]
        edges += [dict(source=s,destination=d,amount=a,balances=b) for s,d,a,b in [
            (1,1,1,[0,2**31-1,0]),(0,1,1,[1,2**31-1,0]),(2,1,1,[0,-2**31,1])]]
        check(matrix+edges)
        for name,target,source in [
            ('allow','bank.transfer','return {evaluate=function(...)return "transferred" end}'),
            ('refused','bank.transfer','return {evaluate=function(...)return "refused" end}'),
            ('unsupported','bank.transfer','return {evaluate=function(...)return "unsupported" end}'),
            ('settlement-error','bank.transfer','return {evaluate=function(...)error("attempt-private-rule")end}'),
            ('decline','bank.robbery-admission','return {admit=function()return nil end}'),
            ('force','bank.robbery-admission','return {admit=function()host.schedule(host.now()+5);return nil end}'),
            ('admission-error','bank.robbery-admission','return {admit=function()host.schedule(host.now()+5);error("attempt-private-rule")end}'),
            ('admission-budget','bank.robbery-admission','return {admit=function()while true do end end}'),
        ]:
            pack=root/name;manifest=gameplay_pack(pack)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('bank-transfer-v1' if target == 'bank.transfer' else 'bank-robbery-admission-v1')
            declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/rule.lua'
            (pack/declaration['script']).write_text(source);manifest['behaviors']={'rule':declaration}
            manifest['replacements']={'hacker-elite:'+target:'rule'};write_json(pack/'manifest.json',manifest)
            cases=[dict(source=s,destination=d,amount=a) for s,d,a in itertools.product(range(3),range(3),[-1,0,17])]
            if name=='decline':cases += [dict(full_queue=True),dict(unknown_links=True,extra=False)]
            if name=='force':cases += [dict(source=1,destination=0),dict(full_queue=True,amount=0),dict(unknown_world=True)]
            observed=check(cases,name,pack)
            if name=='admission-budget':assert all(row['failure']==1 for row in observed)
        print('Current/additional account writes, raw-key admission, refused attempts, selected policy, codec and atomic failures passed')
