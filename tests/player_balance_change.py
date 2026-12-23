# SPDX-License-Identifier: GPL-3.0-or-later
"""Current-account arithmetic and selected overdraft/factory/assignment composition."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fixtures.player_balance_change import expected

TARGET='player.balance-change'

if __name__=='__main__':
    binary,data,base=[Path(p).resolve() for p in sys.argv[1:4]]
    model=json.loads((base/'manifest.json').read_text())
    with tempfile.TemporaryDirectory(prefix='he balance change ') as directory:
        root=Path(directory)
        def invoke(cases,replacement=None,load_error=None):
            write_json(root/'cases.json',cases)
            command=[str(binary),str(data),str(base),str(root)]
            if replacement:command.append(str(replacement))
            result=subprocess.run(command,capture_output=True,text=True,timeout=120)
            if load_error:
                assert result.returncode!=0 and load_error in result.stderr,result
                return True
            assert result.returncode==0 and not result.stdout and not result.stderr,result
            return json.loads((root/'observed.json').read_text())
        def verify(cases,values,variant='default'):
            for case,value in zip(cases,values,strict=True):
                before,actual=value['before'],value['actual']; want=expected(case,before,variant)
                if want.get('error'):
                    assert actual.get('error'),(case,actual)
                    continue
                assert not actual.get('error'),(case,actual)
                after=actual['after']; logs=after['account']['logs']
                assert after['account']['balance']==want['balance'],(case,after['account'])
                assert len(logs)==want['logs']
                log=logs[case.get('logs',0)]
                assert (log['date'],log['source'],log['owner'],log['type'],log['suspicious'])==want['log']
                assert log['description']['behavior']==want['description_behavior']
                assert len(after['missions'])==want['missions']
                if not want['fined']:
                    assert after['random_state']==before['random_state'] and after['mission_board']==before['mission_board']
                    continue
                oracle=want['fine']
                mission=after['missions'][-1]; fine=mission['fine']
                assert (fine['destination']['bank'],fine['destination']['number'],fine['amount'],fine['due_date'],fine['payer'])==(
                    oracle['bank'],oracle['account'],oracle['amount'],oracle['due'],oracle['payer']),(case,fine,oracle)
                assert after['random_state']==oracle['seed']
                assert mission['id']==want['id']
                assert after['mission_board']['next_mission_id']==want['id']+1
                assert value['actual']['offence']==want['offence']
        cases=[dict(balance=b,amount=a) for b,a in itertools.product([-(2**31),-3,0,1,499,2**31-1],[-(2**31),-501,-1,0,1,2**31-1])]
        cases += [dict(date=d) for d in [1,86399,86400,2**32-1-604800,2**32-1]]
        cases += [dict(**{key:value}) for key,value in [('logs',4095),('logs',4096),('full',True),('exhausted',True),('last_id',True),('no_financial',True),('cancelled',True),('bad_caption',True)]]
        cases += [dict(no_financial=True,amount=0),dict(no_financial=True,balance=-2,amount=1)]
        verify(cases,invoke(cases))
        def pack(name,source,key=TARGET,mutate=None):
            folder=root/name; manifest=gameplay_pack(folder);manifest['id']='org.example.'+name
            manifest['dependencies']={'org.hackerelite.base':model['version']}
            feature={TARGET:'player-balance-change-v1','missions.fine':'fine-mission-v2','missions.fine-assignment':'fine-assignment-v1'}[key]
            manifest['requires'].append(feature)
            declaration=copy.deepcopy(model['behaviors'][key]);declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'rule':declaration};manifest['replacements']={'org.hackerelite.base:'+key:'rule'}
            if mutate:mutate(manifest)
            write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(source)
            return folder
        focused=[{},dict(balance=-2,amount=1),dict(balance=10,amount=-1)]
        decline=pack('decline','return {changed=function(amount,balance) return nil end}')
        verify(focused,invoke(focused,decline),'decline')
        forced=pack('forced','local calls=0; return {changed=function(amount,balance) calls=calls+1; host.fine(17*calls,host.date()+60,"org.hackerelite.base:bank.overdraft.offence"); return nil end}')
        verify(focused,invoke(focused,forced),'forced')
        source=behavior_script(base, 'missions.fine').read_text().replace('host.fine(bank, account, amount, due, payer,',
            'host.fine(bank, account, amount+17, due+60, payer .. " custom",')
        verify(focused,invoke(focused,pack('factory',source,'missions.fine')),'factory')
        advance=pack('advance','return {assign=function(payment,status) host.pay(1000,"org.hackerelite.base:mail.payment.description"); return nil end}','missions.fine-assignment')
        verify([{}],invoke([{}],advance),'advance')
        fine='host.fine(500,host.date()+60,"org.hackerelite.base:bank.overdraft.offence");'
        errors={
            'late':fine+'error("balance-private-marker")', 'duplicate':fine+fine,
            'date':'host.fine(1,0,"org.hackerelite.base:bank.overdraft.offence")',
            'amount':'host.fine(2147483648,host.date(),"org.hackerelite.base:bank.overdraft.offence")',
            'budget':'while true do end', 'result':'return true',
        }
        for name,body in errors.items():
            result='' if name=='result' else '; return nil'
            replacement=pack(name,'return {changed=function(amount,balance) '+body+result+' end}')
            actual=invoke([{}],replacement)[0]['actual']
            assert actual.get('error'),name
            if name=='budget':assert actual.get('failure')==1,actual
        module=pack('module','host.date(); return {changed=function() return nil end}')
        assert invoke([{}],module)[0]['actual'].get('error')
        for name,mutate in [
            ('schema',lambda m:m['behaviors']['rule'].update(state_schema=1)),
            ('signature',lambda m:m['behaviors']['rule']['exports']['changed'].update(arguments=['integer'])),
            ('feature',lambda m:m['requires'].remove('player-balance-change-v1')),
        ]:
            replacement=pack(name,'return {changed=function() return nil end}',mutate=mutate)
            if name=='schema':assert invoke([{}],replacement,load_error='unsupported-provider-state')
            elif name=='signature':assert invoke([{}],replacement,load_error='incompatible public contract')
            else:assert invoke([{}],replacement)[0]['actual'].get('error'),name
        for key,export in [('missions.fine','generate'),('missions.fine-assignment','assign')]:
            for kind,body in [('late','error("balance-private-marker")'),('budget','while true do end')]:
                replacement=pack(export+kind,'return {'+export+'=function(...) '+body+' end}',key)
                actual=invoke([{}],replacement)[0]['actual']
                assert actual.get('error'),(key,kind,actual)
                if kind=='budget':assert actual.get('failure')==1,actual
        late_advance=pack('late-advance','return {assign=function(payment,status) host.pay(1000,"org.hackerelite.base:mail.payment.description"); error("balance-private-marker"); return nil end}','missions.fine-assignment')
        assert invoke([{}],late_advance)[0]['actual'].get('error')
        print(f'{len(cases)} native arithmetic/date/capacity cases; custom consequences, nested failures and saved candidates passed')
