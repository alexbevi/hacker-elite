# SPDX-License-Identifier: GPL-3.0-or-later
"""Empty target pools publish a complete constructor before employer comparison."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from all_theft_dispatch import resource_fixtures as resources
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fixtures.all_theft_birth import expected,selection
from fixtures.internal_services import ConstructorRandom


def fixtures(root,base,case):
    resources(root,'native')
    model=json.loads((base/'manifest.json').read_text())
    source=behavior_script(base, 'missions.generate').read_text()
    initial='initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert source.count(initial)==1
    source=source.replace(initial,'initialize=function() return nil end')
    if case.get('legacy'):
        source = source.replace("host.system_running", "host.system_enabled")
    if case.get('two'):
        source=source.replace('return attempts(date, rank, 1, false, connected)','return attempts(date, rank, 2, false, connected)')
    if case.get('late'):
        birth = '\n                    target = host.internal_services(draw_company(companies))'
        assert source.count(birth) == 1
        source = source.replace(birth, birth + '\n                    error("birth-private-marker")')
    if case.get('cadence'):
        source=source.replace('return initial and date or date + 720 * 60','return date')
    def pack(folder,rules):
        manifest=gameplay_pack(folder);manifest['id']='org.example.birth-'+folder.name;manifest['dependencies']={'org.hackerelite.base':model['version']}
        manifest['behaviors'],manifest['replacements']={},{}
        manifest['requires'].append('computer-revelation-v1')
        for index,(target,feature,text) in enumerate(rules):
            key='rule'+str(index);declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/'+key+'.lua'
            manifest['requires'].append(feature);manifest['behaviors'][key]=declaration
            manifest['replacements']['org.hackerelite.base:'+target]=key
            (folder/declaration['script']).write_text(text)
        write_json(folder/'manifest.json',manifest)
    pack(root/'parent',[('missions.generate','mission-generation-v15' if case.get('legacy') else 'mission-generation-v24',source)])
    if case.get('factory'):
        original=behavior_script(base, 'world.internal-services').read_text()
        marker='    host.account(address, "admin", password_word(passwords), 1)\n    return address'
        assert original.count(marker)==1
        body=('return {internal_services=function(company) host.random(0,999);'
            'host.computer("77.8.9.10",company .. " Internal Services Machine",company,"org.hackerelite.base:world.computer.internal",'
            '"org.hackerelite.base:world.company.name",10,20,true,1,true,2,15,3,45,true,true);'
            'host.bank("77.8.9.10",20);host.account("77.8.9.10","admin","own",1);return "77.8.9.10" end}') if case.get('custom') else (
            'return {internal_services=function() while true do end end}' if case.get('budget') else
            original.replace(marker,marker.replace('    return address','    error("birth-private-marker")\n    return address')))
        pack(root/'factory',[('world.internal-services','internal-services-v1',body)])
    rules=[]
    for target,feature in [('missions.generate','mission-generation-v24'),('world.internal-services','internal-services-v1'),('missions.all-deletion-generation','all-deletion-generation-v1') if case.get('deletion') else ('missions.all-theft-generation','all-theft-generation-v1')]:
        exports=model['behaviors'][target]['exports']
        rules.append((target,feature,'local function fail() error("birth-private-marker") end\nreturn {'+
            ','.join(spec['function']+'=fail' for spec in exports.values())+'}'))
    pack(root/'poison',rules)


def run(binary,data,base,root,case):
    root.mkdir();fixtures(root,base,case);write_json(root/'case.json',case)
    result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=100)
    assert result.returncode==0,(case,result.stderr)
    assert 'birth-private-marker' not in result.stderr
    value=json.loads((root/'observed.json').read_text())
    if case.get('error'):
        assert 'error' in value, f'Expected a failed birth for {case}'
        if case.get('budget'):assert value['error']==1,value
        return value
    assert 'error' not in value,(case,value)
    before,after=value['before'],value['generation'];want=expected(case,before);born=want['born']
    assert value.get('stale',False)==case.get('stale',False)
    assert after['random_state']==want['seed'],(case,after['random_state'],want['seed'])
    count=len(before['company_world']['computers']);computer=after['company_world']['computers'][count]
    source=next(h for h in after['hosts'] if h['address']==born['address'])
    assert computer['address']==born['address'] and computer['company']==before['company_world']['companies'][want['owner']]['name']
    assert (source['x'],source['y'])==(born['x'],born['y'])
    assert computer['records']['entries'][0]['fields']['Password']==born['password']
    assert len(computer['logs'])==len(born['logs'])
    for pair,origin in zip(computer['logs'],born['logs'],strict=True):
        assert pair['visible']==pair['original']==dict(date=before['date'],source=origin,owner=' ',type=1,suspicious=0,data=['Accessed File',None,None])
    offer=want['offer'];offers=after['mission_board']['offers']
    assert len(offers)==(1 if offer else 0)
    assert len(after['hosts'])==len(before['hosts'])+(2 if offer and not case.get('deletion') else 1)
    assert after['mission_board']['next_mission_id']==before['mission_board']['next_mission_id']+len(offers)
    expected_files=offer['files'] if offer else born['files']
    actual_files=[dict(id=f['id'],**{('software' if k=='software_type' else k):v for k,v in f['data'].items()}) for f in source['files']['entries']]
    assert actual_files==[{k:v for k,v in file.items() if k!='start'} for file in expected_files]
    if offer:
        mission=offers[0]['mission']
        assert mission['target']==born['address'] and mission['data']=='ALL' and mission['payment']==offer['payment']
        if case.get('deletion'):
            assert mission['type']==2 and mission['all_deletion_category']==offer['category']
            assert 'all_file_theft' not in mission and mission['links']==[born['address']] and not mission.get('codes', [])
        else:
            objective=mission['all_file_theft']
            assert objective['delivery']==offer['delivery'] and objective['file_count']==offer['count'] and objective['total_size']==offer['total']
            delivery=next(c for c in after['company_world']['computers'] if c['address']==objective['delivery'])
            assert delivery['layout']=='file-server' and delivery['records']['entries'][0]['fields']['Password']==offer['password']
    if not case.get('stale'):
        restored=subprocess.run([str(binary),str(data),str(base),str(root),'--restore'],capture_output=True,text=True,timeout=50)
        assert restored.returncode==0,(case,restored.stderr)
        assert json.loads((root/'restored.json').read_text())==value['saved']
    return value


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he theft target birth ') as directory:
        root=Path(directory)
        first=run(binary,data,base,root/'native',dict(seed=8))
        companies=first['before']['company_world']['companies'];same=[]
        for seed in range(1,1000):
            _,kind,family,employer,owner,_=selection(seed,companies)
            if kind<40 and family==1 and employer==owner:same.append(seed)
        run(binary,data,base,root/'same',dict(seed=same[0]))
        two=None
        for seed in same:
            want=expected(dict(seed=seed),first['before'])
            random=ConstructorRandom(want['seed'])
            kind,employer,family=random.draw(0,2**31-1)*100//2**31,random.scaled(2),random.scaled(2)
            if kind<80 and family==0 and employer==want['owner']:
                two=seed;break
        assert two is not None
        run(binary,data,base,root/'two',dict(seed=two,two=True))
        run(binary,data,base,root/'custom',dict(seed=8,factory=True,custom=True))
        run(binary,data,base,root/'stale',dict(seed=8,stale=True))
        run(binary,data,base,root/'last-slot',dict(seed=same[0],room=1))
        extra=[dict(name=name,type=0 if name=='Inactive' else 2) for name in ['Player','Government','Uplink','Sample Company','ARC','Arunmor','Darwin Research Associates','Inactive']]
        for seed in range(1,1000):
            _,kind,family,employer,owner,rejected=selection(seed,companies+extra)
            if kind<40 and family==1 and employer!=owner and rejected:
                break
        else:
            raise AssertionError('No excluded-company vector')
        run(binary,data,base,root/'excluded',dict(seed=seed,excluded=True))
        for name,flags in [('factory-late',dict(factory=True)),('budget',dict(factory=True,budget=True)),('parent-late',dict(late=True)),('cadence',dict(cadence=True)),('legacy',dict(legacy=True)),('collision',dict(collision=True)),('full',dict(room=0)),('delivery-full',dict(room=1))]:
            run(binary,data,base,root/name,dict(seed=8,error=True,**flags))
        print('Empty-pool target/offer publication, same-employer birth, later visibility, selected constructor, rollback, stale guard and saved opening passed')
