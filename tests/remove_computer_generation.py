# SPDX-License-Identifier: GPL-3.0-or-later
"""Default kind-8 vectors, scoped replacements and checked live mainframe birth."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from all_theft_dispatch import resource_fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fixtures.remove_computer_generation import expected, captions, PAYMENT_STORE_VECTOR
from fixtures.internal_services import ConstructorRandom


def pack(root, base, name, rules):
    model=json.loads((base/'manifest.json').read_text());folder=root/name
    manifest=gameplay_pack(folder);manifest['dependencies']={'hacker-elite':model['version']}
    manifest['behaviors'],manifest['replacements']={},{}
    for i,(target,feature,source) in enumerate(rules):
        key='rule'+str(i);declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']=f'scripts/{key}.lua'
        if target == 'missions.target-order':
            declaration.pop('imports')
        manifest['requires'].append(feature);manifest['behaviors'][key]=declaration
        manifest['replacements']['hacker-elite:'+target]=key
        (folder/declaration['script']).write_text(source)
    if any(operation.get('optional') for rule in manifest['behaviors'].values()
           for operation in rule['exports'].values()):
        manifest['requires'].append('optional-exports-v1')
    write_json(folder/'manifest.json',manifest)


def fixtures(root, base):
    normal=behavior_script(base, 'missions.generate').read_text()
    initial='initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert normal.count(initial)==1
    live=normal.replace(initial,'initialize=function() return nil end')
    pack(root,base,'live-parent',[('missions.generate','mission-generation-v19',live)])
    pack(root,base,'poison',[('missions.generate','mission-generation-v19','error("remove-generation-private")')])
    custom='''local function generate(date)
      local prefix="hacker-elite:missions.remove-computer."
      local id=host.remove_computer_offer(1,2,9,777,0,0,date,"hacker-elite:world.company.name",prefix.."description",prefix.."public",prefix.."details")
      host.offer_text(id,"employer","company",host.company_name(1))
      host.offer_integer(id,"public-details","payment",777)
      host.offer_integer(id,"public-details","difficulty",9)
      host.offer_reference(id,"public-details","rank","hacker-elite:desktop.status.rating.uplink.unregistered")
      host.offer_text(id,"details","location",host.computer_text(2,"name"))
      host.offer_text(id,"details","address",host.computer_text(2,"address"))
      host.offer_contact(id,888,prefix.."money",prefix.."target","")
      host.offer_text(id,"contact-target","company",host.computer_text(2,"company"))
      return nil
    end
    return {initialize=generate,generate=generate,next_deadline=function(date)return date+43200 end,
      computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,file_completed=function()return "declined" end}'''
    variants={
        'custom':custom,
        'module':'host.central_mainframe(1)\n'+custom,
        'index':custom.replace('offer(1,2,9,','offer(1,0,9,'),
        'range':custom.replace('offer(1,2,9,','offer(1,2,65536,'),
        'date':custom.replace('777,0,0,date,','777,0,0,0,'),
        'argument':custom.replace('"contact-target","company"','"contact-target","absent"'),
        'late':custom.replace('      return nil','      error("remove-generation-private");return nil'),
        'legacy':custom,
        'birth-late':normal.replace('target = host.central_mainframe(owner)','target = host.central_mainframe(owner);error("remove-generation-private")'),
    }
    for name,source in variants.items():
        pack(root,base,name,[('missions.generate','mission-generation-v18' if name=='legacy' else 'mission-generation-v19',source)])
    factory=behavior_script(base, 'world.central-mainframe').read_text();at=factory.rfind('    return address')
    assert at>=0
    pack(root,base,'factory-late',[('world.central-mainframe','central-mainframe-v1',factory[:at]+'    error("remove-generation-private")\n'+factory[at:])])
    manifest=json.loads((root/'factory-late/manifest.json').read_text());manifest['requires'].append('computer-revelation-v1')
    write_json(root/'factory-late/manifest.json',manifest)
    resource_fixtures(root,'native')


def check_target_order(binary, data, base, root):
    scenario = Path(__file__).parent / 'lua/scenarios/mission_target_order.lua'
    pack(root, base, 'target-order', [
        ('missions.generate', 'mission-generation-v25', scenario.read_text()),
        ('missions.target-order', 'mission-target-order-v1', '''
return {run = function(count)
    for index = count, 1, -1 do host.visit(index) end
    return nil
end}
'''),
    ])
    result = subprocess.run([binary, data, base, root, '--target-order'],
                            capture_output=True, text=True, timeout=90)
    assert result.returncode == 0, result.stderr


def compare(case,value):
    if case.get('error'):
        assert 'error' in value,(case,value)
        return
    assert 'error' not in value,(case,value)
    if case.get('provider')=='custom':
        target=value['before']['company_world']['computers'][1]
        wanted=dict(seed=case['seed'],next=value['before']['mission_board']['next_mission_id']+1,births=[],offers=[captions(dict(
            id=value['before']['mission_board']['next_mission_id'],target=target['address'],location=target['name'],owner=target['company'],
            difficulty=9,payment=777,minimum=0,accept=0,date=value['before']['date'],maximum=888))])
    else:
        wanted=expected(case,value['before'])
        for generated in wanted['offers']:generated.pop('payment_store')
    actual=value['summary'];assert {key:wanted[key] for key in ['seed','next','offers']}==actual,(case,actual,wanted)
    if 'masks' in value:assert value['masks']==value['reads']==len(wanted['births'])
    before_count=len(value['before']['company_world']['computers'])
    assert len(value['after']['company_world']['computers'])==before_count+len(wanted['births'])
    for i,born in enumerate(wanted['births']):
        computer=value['after']['company_world']['computers'][before_count+i]
        host=next(h for h in value['after']['hosts'] if h['address']==born['address'])
        assert computer['address']==born['address'] and computer['records']['entries'][0]['fields']['Password']==born['password']
        assert computer['running'] and not computer['externally_open'] and computer['security']['type']==4
        assert (host['x'],host['y'])==(born['x'],born['y']) and host['files']['memory']==born['memory']
        files=[dict(id=f['id'],**{('software' if key=='software_type' else key):value for key,value in f['data'].items()}) for f in host['files']['entries']]
        assert files==born['files']
        assert computer['high_security']==[dict(kind='password',security=10),dict(kind='voice',security=10)]
        assert computer['revelation_version']==0.0
        assert len(computer['logs'])==len(born['logs'])
        for pair,origin in zip(computer['logs'],born['logs'],strict=True):
            assert pair['visible']==pair['original']==dict(date=value['before']['date'],source=origin,owner=' ',type=1,suspicious=0,data=['Accessed File',None,None])


if __name__=='__main__':
    binary,data,base=[Path(value).resolve() for value in sys.argv[1:]]
    with tempfile.TemporaryDirectory(prefix='he remove generation é ') as directory:
        root=Path(directory);fixtures(root,base)
        check_target_order(binary, data, base, root)
        birth_seed=next(seed for seed in range(1,1000) if 60<=ConstructorRandom(seed).draw(0,2**31-1)*100//2**31<70)
        cases=[dict(seed=seed,rank=rank,initial=initial) for seed in [1,3,12345,24680,0xdeadbeef,0xffffffff]
               for rank in [6,7,10] for initial in [False,True]]
        cases.append(dict(seed=PAYMENT_STORE_VECTOR['seed'],rank=10))
        cases += [dict(seed=seed,rank=10,initial=initial,**{flag:True}) for seed in [birth_seed,12345,24680]
                  for initial in [False,True] for flag in ['birth','offline','protected','government','extra','excluded']]
        # Seed 30 draws the second slot. It must retain the repeated first match.
        cases += [dict(seed=birth_seed, same_name=True, offline=True),
                  dict(seed=30, same_name=True, extra=True),
                  dict(seed=30, extra=True, reorder=True)]
        cases += [dict(seed=birth_seed,birth=True,**values) for values in [dict(provider='birth-late',error=True),dict(provider='factory-late',error=True),
            dict(no_source=True,error=True),dict(source_error=True,error=True),dict(cancel=True,error=True),dict(full=True,error=True)]]
        cases += [dict(seed=birth_seed,provider=name,error=name!='custom') for name in ['custom','module','index','range','date','argument','late','legacy']]
        write_json(root/'cases.json',cases)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=240)
        assert result.returncode==0,result.stderr
        assert 'remove-generation-private' not in result.stdout+result.stderr
        values=json.loads((root/'observed.json').read_text());assert len(values)==len(cases)
        for case,value in zip(cases,values,strict=True):
            compare(case,value)
            if case['seed']==PAYMENT_STORE_VECTOR['seed']:
                assert value['summary']['offers'][0]['payment']==PAYMENT_STORE_VECTOR['payment']
        write_json(root/'live.json',dict(seed=birth_seed))
        for mode in ['live','offline-distinct','offline-collision','restore','restore-collision']:
            result=subprocess.run([str(binary),str(data),str(base),str(root),'--'+mode],capture_output=True,text=True,timeout=90)
            assert result.returncode==0,result.stderr
            if not mode.startswith('restore'):
                value=json.loads((root/(mode+'-observed.json')).read_text())
                compare(dict(seed=birth_seed,rank=10),value)
        print('Kind-8 vectors, selected providers, same-name births, recurring publication and saved restart passed')
