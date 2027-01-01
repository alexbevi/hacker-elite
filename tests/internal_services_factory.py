# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected Internal Services birth, native draws, rollback and saved inspection."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fixtures.internal_services import expected, ConstructorRandom


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    default = behavior_script(base, 'world.internal-services').read_text()
    computer = 'host.computer("77.8.9.10",company .. " Internal Services Machine",company,"hacker-elite:world.computer.internal","hacker-elite:world.company.name",10,20,true,1,true,2,15,3,45,true,true);'
    bodies = {
        'custom': computer + '''host.bank("77.8.9.10",3)
            local locations = host.location_count()
            assert(host.location_address(locations - 1) == "10.20.30.41")
            assert(host.location_address(locations) == "77.8.9.10")
            assert(host.location_index_address(1) == "77.8.9.10")
            assert(not host.file("77.8.9.10","too-big",1,4,0,0,1.0,0))
            assert(host.file("77.8.9.10","custom",2,3,4,2,2.5,9))
            host.log("77.8.9.10",host.world_date(),"custom-source"," ",0,1,"org.example.internal:background")
            host.account("77.8.9.10","admin","custom-word",1);return "77.8.9.10"''',
        'error': 'error("internal-factory-private")',
        'late': computer+'host.bank("77.8.9.10",3);assert(host.file("77.8.9.10","custom",1,1,0,0,1.0,0));error("internal-factory-private")',
        'existing': 'return "10.20.30.41"',
        'existing-write': 'host.account("10.20.30.41","admin","changed",1);return "10.20.30.41"',
        'no-bank': computer+'return "77.8.9.10"',
        'double': computer+computer.replace('77.8.9.10','77.8.9.11')+'return "77.8.9.10"',
        'wrong-kind': computer.replace(',2,15,3,45,',',4,15,3,45,')+'host.bank("77.8.9.10",3);return "77.8.9.10"',
        'wrong-owner': computer.replace(',company,"hacker-elite:',',"Other Company","hacker-elite:')+'host.bank("77.8.9.10",3);return "77.8.9.10"',
        'resource': 'return host.resource("../data/wordlist.txt")',
        'world': 'host.world();return "10.20.30.41"',
        'budget': 'while true do end',
        'heap': 'return string.rep("x",9000000)',
        'module': 'return "10.20.30.41"',
        'feature': 'return "10.20.30.41"',
        'signature': 'return "10.20.30.41"',
    }
    for name in [*bodies, 'words']:
        folder = root/name
        manifest = gameplay_pack(folder);manifest['id'] = 'org.example.internal'
        manifest['requires'] += ['messageformat-v1'] + ([] if name=='feature' else ['internal-services-v1'])
        manifest['requires'].append('computer-revelation-v1')
        manifest['dependencies'] = {'hacker-elite':model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.internal-services'])
        declaration['script'] = 'scripts/create.lua'
        if name=='signature':
            declaration['exports']['create']['arguments'] = ['boolean']
        manifest['behaviors'] = {'factory':declaration}
        manifest['replacements'] = {'hacker-elite:world.internal-services':'factory'}
        if name == 'custom':
            manifest['requires'] += ['world-name-order-v1', 'computer-activity-v1']
            for target, name_in_pack in (('world.name-order', 'order'), ('world.computer-activity', 'activity')):
                rule = dict(model['behaviors'][target], script=f'scripts/{name_in_pack}.lua')
                rule.pop('imports', None)
                manifest['behaviors'][name_in_pack] = rule
                manifest['replacements']['hacker-elite:' + target] = name_in_pack
            (folder/'scripts/order.lua').write_text('''
return {run = function(count)
    for index = count, 1, -1 do host.visit(index) end
    return nil
end}
''', encoding='utf-8')
            (folder/'scripts/activity.lua').write_text('''
return {update = function(computers, locations)
    assert(computers == 3 and locations > computers)
    assert(host.has_files(1) and not host.has_files(computers))
    assert(host.add_log(1, 1, "org.example.internal:background"))
    return nil
end}
''', encoding='utf-8')
            scenario = Path(__file__).parent / 'lua/scenarios/world_name_order.lua'
            (root/'world_name_order.lua').write_text(scenario.read_text(encoding='utf-8'), encoding='utf-8')
        write_json(folder/'manifest.json', manifest)
        write_json(folder/'locales/en.json', {'format_version':1,'locale':'en','messages':{'background':'Custom background'}})
        source = default.replace('data/wordlist.txt','data/custom-words.txt') if name=='words' else 'return {internal_services=function(company) '+bodies[name]+' end}'
        if name=='module':
            source = 'host.world_date();'+source
        (folder/'scripts/create.lua').write_text(source)


def verify(case, value):
    before, actual = value['before'], value['actual']
    rejected = case.get('reject') or case.get('provider') not in (None,'words','custom')
    if rejected:
        assert actual.get('error'), (case, actual)
        if case.get('cancelled') or case.get('cancel_mask'):
            assert actual.get('failure')==4, (case, actual)
        if case.get('provider')=='budget':
            assert actual.get('failure')==1
        return
    assert not actual.get('error'), (case, actual)
    after = actual['after'];host = after['hosts'][-1];computer = after['company_world']['computers'][-1]
    assert actual['address']==host['address']==computer['address']
    if case.get('provider')=='custom':
        assert after['random_state']==before['random_state'] and actual['masks']==actual['reads']==0
        assert host['address']=='77.8.9.10' and host['files']['memory']==[0,0,0]
        files=host['files']['entries'];assert len(files)==1 and files[0]['id']==1 and files[0]['data']['title']=='custom'
        assert computer['logs'][0]['visible']['data']==['Custom background',None,None]
        assert computer['records']['entries'][0]['fields']['Password']=='custom-word'
        return
    want = expected(case, before)
    assert after['random_state']==want['seed'], (case, after['random_state'], want['seed'])
    assert actual['masks']==actual['reads']==1
    company = case.get('company','Fixture Company')
    assert computer['name']==company+' Internal Services Machine' and computer['company']==company
    assert (host['address'],host['x'],host['y'])==(want['address'],want['x'],want['y'])
    assert (host['listed'],host['display'],host['targetable'])==(True,1,company!='Government')
    assert computer['running'] and computer['externally_open']
    assert 'layout' not in computer
    assert computer['login_difficulty']==want['difficulty']
    security=computer['security']
    assert (security['type'],security['speed'],security['action'])==(2,want['speed'],want['action'])
    assert [[s['type'],s['level']] for s in security['systems']]==want['systems']
    assert all(s['enabled'] for s in security['systems'])
    bank=host['files'];assert len(bank['memory'])==want['capacity'] and bank['memory']==want['memory']
    assert not bank['formatted'] and bank['next_id']==len(want['files'])+1
    files=[dict(id=f['id'],**{('software' if k=='software_type' else k):v for k,v in f['data'].items()}) for f in bank['entries']]
    assert files==want['files'], (case,files,want['files'])
    assert len(computer['logs'])==len(want['logs'])
    for pair,source in zip(computer['logs'],want['logs'],strict=True):
        assert pair['visible']==pair['original']==dict(date=before['date'],source=source,owner=' ',type=1,suspicious=0,data=['Accessed File',None,None])
    assert computer['records']['entries'][0]['fields']==dict(Name='admin',Password=want['password'],Security='1')


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he internal services ') as directory:
        root=Path(directory);fixtures(root,base)
        cases=[dict(seed=seed,size=size) for seed in [1,17,12345,2**32-1] for size in [0,1,2,5,8,9,10,11,12,25,2**31-1]]
        # The x87 capacity is 95 at seed 11042 and the file count is 9 at seed 876486.
        # Binary32 normal arithmetic gives 96 and 10, respectively.
        cases.extend([dict(seed=11042), dict(seed=876486)])
        cases += [dict(seed=7,alternating=True),dict(company='Government'),dict(company='A'),dict(company='AB'),dict(company='éA'),dict(company='€x'),dict(company='A'*37)]
        random=ConstructorRandom(12345);occupied=[[random.scaled(593),random.scaled(314)] for _ in range(33)]
        cases.append(dict(seed=12345,occupied=occupied))
        cases += [dict(reject=True,**{flag:True}) for flag in ['duplicate','full','cancelled','cancel_mask','missing_mask','bad_mask','throw_mask','water','missing_words','empty_words','unknown_company']]
        cases += [dict(reject=True,company=name) for name in ['A'*38,'é€']]
        cases += [dict(provider='custom', missing_mask=True, ordered_sweep=True)]
        cases += [dict(provider=p) for p in ['words','error','late','existing','existing-write','no-bank','double','wrong-kind','wrong-owner','resource','world','budget','heap','module','feature','signature']]
        cases[0]['save']=True
        write_json(root/'cases.json',cases)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],text=True,capture_output=True,timeout=240)
        assert result.returncode==0,result.stderr
        assert 'internal-factory-private' not in result.stderr
        observed=json.loads((root/'observed.json').read_text())
        for case,value in zip(cases,observed,strict=True):verify(case,value)
        restored=subprocess.run([str(binary),str(data),str(base),str(root),'--inspect'],text=True,capture_output=True,timeout=30)
        assert restored.returncode==0,restored.stderr
        assert json.loads((root/'restored.json').read_text())==observed[0]['actual']['after']
        print(f'{len(cases)} internal constructor cases, independent RNG/files/logs, custom replacement, rollback and saved inspection passed')
