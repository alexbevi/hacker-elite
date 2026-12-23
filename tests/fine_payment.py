# SPDX-License-Identifier: GPL-3.0-or-later
"""Original receipt matching, deferred native fallback and failure ordering."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

TARGET='org.hackerelite.base:missions.fine-payment'


def receipt(amount='1000',payer='Agent',kind=7,**fields):
    return {'original':dict(type=kind,data=[None,amount,payer],**fields)}


def oracle(test):
    reads=dict(destination=0,player=0,count=0,owners=[])
    def result(outcome):return dict(outcome=outcome,reads=reads)
    if test.get('cancelled') or test.get('due',1)==0 or not test.get('payer','Agent') or len(test.get('payer','Agent').encode())>63:
        return result('error')
    reads['destination']=1
    if test.get('destination_error') or test.get('typed_error')=='destination' or test.get('cancel_destination'):
        return result('error')
    logs=test.get('logs',[])
    if logs is None:return result('unsupported')
    def scan(name):
        for pair in logs:
            log=pair.get('original')
            if log is None or log.get('type',7)!=7:continue
            data=log.get('data',[None]*3)
            if data[1] is None or data[2] is None:return 'unsupported'
            if data[1]==str(test.get('amount',1000)) and data[2]==name:return 'paid'
        return 'unpaid'
    outcome=scan(test.get('payer','Agent'))
    if outcome!='unpaid':return result(outcome)
    reads['player']=1
    if test.get('player_error') or test.get('typed_error')=='player':return result('error')
    player=test.get('player','Agent')
    if player is None:return result('unsupported')
    if '\0' in player or len(player.encode())>127:return result('error')
    if player!=test.get('payer','Agent'):return result('unpaid')
    reads['count']=1
    if test.get('count_error') or test.get('typed_error')=='count':return result('error')
    owners=test.get('owners',[])
    if owners is None:return result('unsupported')
    if test.get('count',len(owners))>256:return result('error')
    for index,owner in enumerate(owners):
        if test.get('missing_owner'):return result('unsupported')
        reads['owners'].append(index)
        if test.get('owner_error')==index or test.get('typed_error')=='owner':return result('error')
        if owner is None:continue
        if isinstance(owner,dict) and owner.get('unavailable'):return result('unsupported')
        if '\0' in owner or len(owner.encode())>127:return result('error')
        outcome=scan(owner)
        if outcome!='unpaid':return result(outcome)
    return result('unpaid')


def invoke(binary,data,base,root,cases,replacement=None):
    write_json(root/'cases.json',cases)
    command=[str(binary),str(data),str(base),str(root)]
    if replacement:command.append(str(replacement))
    result=subprocess.run(command,text=True,capture_output=True,timeout=120)
    assert result.returncode==0 and not result.stdout and not result.stderr,result
    return json.loads((root/'observed.json').read_text())


if __name__=='__main__':
    binary,data,base=[Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he fine payment ') as folder:
        root=Path(folder)
        cases=[dict(logs=[receipt(amount,payer,kind)],amount=given,payer='Agent') for amount,payer,kind,given in
            itertools.product(['1000','01000','+1000',' 1000','1000.0','999','',None],['Agent','agent','Other','',None],[6,7,1],[1000,0,-1])]
        cases += [dict(logs=[receipt(str(amount),'Agent')],amount=amount,account=amount) for amount in [-(2**31),-1,0,2**31-1]]
        cases += [dict(logs=[{},receipt()]),dict(logs=[receipt('1000','Other',owner='Agent')]),
            dict(logs=[receipt(),receipt(None,None)],player_error=True,count_error=True),
            dict(logs=[receipt('wrong',None),receipt()]),dict(logs=[receipt('500'),receipt('500')]),
            dict(logs=[receipt(date=1)]),dict(logs=[receipt(date=2**32-1,source='unrelated',owner='Other',suspicious=-17)]),
            dict(logs=[dict(original=receipt()['original'],visible=receipt('0','Other')['original'])]),
            dict(logs=[dict(original=receipt('0','Other')['original'],visible=receipt()['original'])])]
        cases += [dict(logs=[receipt('1000','Old owner')],owners=owners) for owners in
            [[],[None],['Old owner'],[None,'Old owner','unused'],['Agent','Old owner'],['Wrong','Wrong'],[''],
             [{'unavailable':True},'Old owner'],['Old owner',{'unavailable':True}],[None,{'unavailable':True}]]]
        cases += [dict(logs=[receipt('1000','')],owners=['']),dict(logs=[receipt('1000','Old owner')],owners=[None,'Old owner','unused'],owner_error=2),
            dict(logs=[receipt('1000','Old owner'),receipt('0',None)],owners=['Old owner']),
            dict(logs=[],player='Different',count_error=True),dict(logs=[],player=None,count_error=True),
            dict(logs=[receipt()],player=None,owners=None),dict(logs=[],owners=None),dict(logs=None,player_error=True),
            dict(logs=[receipt()],player='x\0y'),dict(logs=[],player='x\0y'),
            dict(logs=[],owners=['x\0y']),dict(logs=[],owners=[],missing_owner=True),dict(logs=[],owners=['Agent'],missing_owner=True),
            dict(logs=[],owners=['x'*128]),dict(logs=[],count=257),dict(logs=[],owner_error=0,owners=['Agent']),
            dict(logs=[receipt('1000','Old owner')],owners=[None,'Old owner'],owner_error=0),
            dict(logs=[],destination_error=True),dict(logs=[],player_error=True),dict(logs=[],count_error=True),
            dict(logs=[],typed_error='destination'),dict(logs=[],typed_error='player'),dict(logs=[],owners=['Agent'],typed_error='owner'),
            dict(logs=[receipt()],cancelled=True),dict(logs=[receipt()],cancel_destination=True),dict(logs=[],due=0),
            dict(logs=[receipt('1000','é'*31+'x')],payer='é'*31+'x'),dict(logs=[],payer='x'*64),dict(logs=[],payer=''),
            dict(logs=[receipt('1000','PLAYER')],owners=['PLAYER']),
            dict(logs=[receipt('1000','Other')]*4096,owners=['Unmatched']*256)]
        values=invoke(binary,data,base,root,cases)
        for index,(test,actual) in enumerate(zip(cases,values,strict=True)):
            expected=oracle(test)
            assert actual['outcome']==expected['outcome'],(index,test,actual,expected)
            assert actual['reads']==expected['reads'],(index,test,actual,expected)
            if test.get('cancelled') or test.get('cancel_destination'):assert actual.get('failure')==4,actual
            if test.get('typed_error'):assert actual.get('failure')==2,actual
        model=json.loads((base/'manifest.json').read_text());native=behavior_script(base, 'missions.fine-payment').read_text()
        def pack(name,script,edit=None):
            path=root/name;manifest=gameplay_pack(path);manifest['id']='org.example.'+name
            manifest['dependencies']={'org.hackerelite.base':model['version']};manifest['requires'].append('fine-payment-v1')
            declaration=copy.deepcopy(model['behaviors']['missions.fine-payment']);declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'query':declaration};manifest['replacements']={TARGET:'query'}
            if edit:edit(manifest)
            write_json(path/'manifest.json',manifest);(path/'scripts/flow.lua').write_text(script);return path
        custom=pack('fine-always-paid','return {evaluate=function() return "paid" end}')
        observed=invoke(binary,data,base,root,[dict(logs=None,player_error=True)],custom)[0]
        assert observed==dict(outcome='paid',reads=dict(destination=0,player=0,count=0,owners=[])),observed
        source_failure=pack('fine-source-failure','return {evaluate=function() host.destination_known();host.player_handle_known();return "paid" end}')
        for test in [dict(destination_error=True),dict(typed_error='destination'),dict(cancel_destination=True)]:
            actual=invoke(binary,data,base,root,[test],source_failure)[0]
            assert actual['outcome']=='error',actual
            assert actual['reads']==dict(destination=1,player=0,count=0,owners=[]),actual
            if test.get('typed_error'):assert actual.get('failure')==2,actual
            if test.get('cancel_destination'):assert actual.get('failure')==4,actual
        failures={
            'module':'host.destination_known();'+native,
            'unknown':'return {evaluate=function() return "other" end}',
            'wrong-kind':'return {evaluate=function() return true end}',
            'scope':'return {evaluate=function() host.random(1,1);return "paid" end}',
            'bad-slot':'return {evaluate=function() host.log_type(-1);return "paid" end}',
            'late':'return {evaluate=function() host.destination_known();error("fine-payment-private-error") end}'}
        for name,script in failures.items():
            replacement=pack('fine-'+name,script)
            assert invoke(binary,data,base,root,[{}],replacement)[0]['outcome']=='error',name
        for name in ['feature','schema','signature','extra-export']:
            def edit(manifest):
                rule=manifest['behaviors']['query']
                if name=='feature':manifest['requires'].remove('fine-payment-v1')
                if name=='schema':rule['state_schema']=1
                if name=='signature':rule['exports']['evaluate']['arguments']=[]
                if name=='extra-export':rule['exports']['extra']=copy.deepcopy(rule['exports']['evaluate'])
            replacement=pack('fine-'+name,'return {evaluate=function() return "paid" end}',edit)
            if name in ['signature','extra-export']:
                rejected=subprocess.run([str(binary),str(data),str(base),str(root),str(replacement)],
                    text=True,capture_output=True,timeout=120)
                assert rejected.returncode==1 and not rejected.stdout and 'incompatible public contract' in rejected.stderr,(name,rejected)
                continue
            actual=invoke(binary,data,base,root,[{}],replacement)[0]
            assert actual==dict(outcome='error',reads=dict(destination=0,player=0,count=0,owners=[])),(name,actual)
        for name,script,kind in [('instructions','return {evaluate=function() while true do end end}',1),
                                ('heap','return {evaluate=function() local x=string.rep("x",16000000);return "paid" end}',2),
                                ('host-calls',native,3)]:
            replacement=pack('fine-limit-'+name,script,lambda m:m['behaviors']['query']['limits'].update(host_calls=1) if name=='host-calls' else None)
            actual=invoke(binary,data,base,root,[dict(logs=[receipt()])],replacement)[0]
            assert actual.get('failure')==kind,(name,actual)
        fresh=pack('fine-fresh','local calls=0;return {evaluate=function()calls=calls+1;if calls~=1 then error("retained") end;return "unpaid" end}')
        assert all(v['outcome']=='unpaid' for v in invoke(binary,data,base,root,[{},{}],fresh))
    print(f'Fine payment: {len(cases)} native scan/fallback/lazy-capture cases, maximum bounds, custom outcomes and typed failures passed')
