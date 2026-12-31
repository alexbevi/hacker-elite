# SPDX-License-Identifier: GPL-3.0-or-later
"""Paid default/custom ALL jobs through real Desktop transfers and saved recurrence."""
import copy
from contextlib import nullcontext
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
from all_theft_generation import expected as theft
from fixtures.all_theft_birth import EXCLUDED
from fixtures.internal_services import ConstructorRandom, expected as constructor
from fixtures.name_index import computer_pool, preorder
from catalog_fixture import write_json
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def prepare(root,base):
    fixtures(root,base)
    for name,w,h in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15),('software/dec',20,15),('software/del',20,15),('software/go',20,15)]:
        (root/f'graphics/{name}.tif').write_bytes(tiff(w,h,3,bytes([30,60,90])*w*h))
    for suffix in ('new', 'defcon'):
        (root / f'graphics/worldmaplarge_mask_{suffix}.tif').write_bytes(tiff(1, 1, 3, bytes([255] * 3)))
    for name, color in [('accessdenied', [140, 0, 0]), ('accessgranted', [0, 140, 0])]:
        (root / f'graphics/{name}.tif').write_bytes(tiff(100, 20, 3, bytes(color) * 2000))
    (root/'data/wordlist.txt').write_text('alpha beta gamma\n')
    (root/'graphics/passwordscreen.tif').write_bytes(tiff(220, 110, 3, bytes([40, 20, 60]) * 220 * 110))
    (root/'graphics/software/lan.tif').write_bytes(tiff(20, 15, 3, bytes([30, 140, 180]) * 20 * 15))
    model=json.loads((base/'manifest.json').read_text());original=behavior_script(base, 'missions.all-theft-generation').read_text()
    def rule(folder,target,feature,source):
        manifest=gameplay_pack(folder);manifest['id']='org.example.'+folder.name
        manifest['dependencies']={'hacker-elite':model['version']};manifest['requires'].append(feature)
        declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'rule':declaration};manifest['replacements']={'hacker-elite:'+target:'rule'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(source)
    marker='initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert original.count(marker)==1
    generation_feature, = (feature for feature in model['requires'] if feature.startswith('mission-generation-v'))
    parent = root / 'theft-parent'
    rule(parent, 'missions.generate', generation_feature, original.replace(marker, 'initialize=function() return nil end'))
    # Background computer activity runs before scheduled offers and shares their RNG.
    manifest = json.loads((parent / 'manifest.json').read_text())
    activity = copy.deepcopy(model['behaviors']['world.computer-activity'])
    activity.pop("imports", None)
    activity['script'] = 'scripts/activity.lua'
    manifest['requires'].append('computer-activity-v1')
    manifest['behaviors']['activity'] = activity
    manifest['replacements']['hacker-elite:world.computer-activity'] = 'activity'
    write_json(parent / 'manifest.json', manifest)
    (parent / activity['script']).write_text('return {update=function() return nil end}\n')
    start=original.index('local function all_theft(')
    end=original.index('\nlocal function all_deletion(',start)
    prefix,body,suffix=original[:start],original[start:end],original[end:]
    for old,new in [
        ('payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100','payment = 777'),
        ('local count = truncate(normal(10.0, 5.0))','local count = truncate(normal(10.0, 5.0)); count = 2'),
        ('local encrypted = math.min(7, truncate(normal(difficulty, difficulty)))','local encrypted = math.min(7, truncate(normal(difficulty, difficulty))); encrypted = 1')]:
        assert body.count(old)==1;body=body.replace(old,new)
    rule(root/'theft-custom','missions.all-theft-generation','all-theft-generation-v1',prefix+body+suffix)


def model(seed,before,birth,custom=False,deletion=False):
    companies=preorder(before['company_world']['companies'])
    random=ConstructorRandom(seed)
    kind=random.draw(0,2**31-1)*100//2**31
    def company():
        while True:
            index=random.scaled(len(companies))
            if companies[index]['type']!=0 and companies[index]['name'] not in EXCLUDED:return index
    employer=company();family=random.scaled(2)
    theft_weight, deletion_weight = {6: (15, 15), 7: (10, 5)}[before['ratings']['uplink']]
    selected = theft_weight <= kind < theft_weight + deletion_weight if deletion else kind < theft_weight
    if not selected or family != 1:
        return None
    occupied=[(h['x'],h['y']) for h in before['hosts']]
    if birth:
        owner=company()
        if employer==owner:return None
        name=companies[owner]['name']
        born=constructor(dict(seed=random.state,company=name,size=companies[owner]['size']),before)
        random=ConstructorRandom(born['seed']);occupied.append((born['x'],born['y']))
        files=copy.deepcopy(born['files'])
        for file in files:
            indexes=[i for i,value in enumerate(born['memory']) if value==file['id']-1];file['start']=indexes[0] if indexes else 0
        capacity=born['capacity']
        source_kind = 2
        address = born['address']
    else:
        candidates = computer_pool(before['company_world']['computers'], before['hosts'], 0x46)
        target=candidates[random.scaled(len(candidates))]
        if target['company']==companies[employer]['name']:return None
        name = target['company']
        source_kind = target['security']['type']
        address = target['address']
        bank = next(h for h in before['hosts'] if h['address'] == address)['files']
        memory = bank['memory']
        capacity = len(memory)
        files = [dict(id=entry['id'], **entry['data'], start=memory.index(index) if entry['data']['size'] else 0)
                 if entry else None for index, entry in enumerate(bank['entries'])]
    case=dict(kind=source_kind,initial=False,files=files,capacity=capacity,prefix=name[:4],occupied=occupied,deletion=deletion)
    if custom:
        case.update(count=2,payment=777)
        if not deletion:case["encrypted"]=1
    return dict(theft(case,before['date']+3602,random), target=address)


def run(command,mode,root):
    print(command[-1]+" "+mode,flush=True)
    result=subprocess.run([*command,mode],cwd=root,capture_output=True,text=True,timeout=600)
    print(result.stdout,end='',flush=True)
    assert 'all-journey-private-key' not in result.stdout+result.stderr
    assert result.returncode==0,result.stderr


if __name__=='__main__':
    binary,data,base=(Path(x).resolve() for x in sys.argv[1:4]);font=Path(__file__).resolve().parent/'fixtures/calendar-fallback.ttf'
    retained=os.environ.get('HE_ALL_THEFT_FIXTURE')
    with nullcontext(retained) if retained else tempfile.TemporaryDirectory(prefix='hacker elite paid ALL ') as directory:
        root=Path(directory);root.mkdir(exist_ok=True)
        if not (root/'theft-parent').exists():prepare(root,base)
        scenarios=['all-theft-captured-default','all-theft-captured-custom','all-theft-birth-default','all-theft-birth-custom']
        if '--protected' in sys.argv:scenarios=['all-theft-protected-birth-default','all-theft-protected-birth-custom']
        if '--mainframe' in sys.argv:scenarios=['all-theft-mainframe-default','all-theft-mainframe-custom']
        if '--lan' in sys.argv:scenarios=['all-theft-lan-default','all-theft-lan-custom']
        if '--scenario' in sys.argv:scenarios=[sys.argv[sys.argv.index('--scenario')+1]]
        for scenario in scenarios:
            birth='-birth-' in scenario;custom=scenario.endswith('custom');protected='-protected-' in scenario;case=root/(scenario+'.json')
            mainframe = '-mainframe-' in scenario
            lan = '-lan-' in scenario
            setup = dict(birth=birth, protected=protected, mainframe=mainframe, lan=lan)
            command=list(map(str,[binary,root,data,base,font,scenario]))
            shutil.rmtree(root/(scenario+'-profiles'),ignore_errors=True)
            write_json(case,setup);run(command,'probe',root)
            before=json.loads((root/(scenario+'-before.json')).read_text())
            memory = before['gateway']['files']['memory']
            free = memory.count(-1)
            max_files = 6 if lan else 9 if mainframe else 7
            for seed in range(1,20000):
                value=model(seed,before,birth)
                if (value and 5 <= value['count'] <= max_files and value['accept'] <= (7 if lan else 6) and
                        max(f['size'] for f in value['files']) <= (14 if protected else 15) and
                        (not (mainframe or lan) or value['total'] <= free)):
                    break
            else:raise AssertionError('No bounded native ALL vector')
            value=model(seed,before,birth,custom)
            write_json(case,dict(setup,seed=seed,payment=value['payment'],rng=value['seed'],target=value['target']))
            # Probe is a new-session inspection, with no journey checkpoint.
            shutil.rmtree(root/(scenario+'-profiles'))
            run(command,'journey',root)
            home=root/(scenario+'-profiles');snapshot={p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}
            run(command,'restart',root)
            assert snapshot=={p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()},'Restart inspection wrote a slot'
            continuous=json.loads((root/(scenario+'-continuous.json')).read_text());resumed=json.loads((root/(scenario+'-resumed.json')).read_text())
            assert continuous==resumed,(scenario,'Paid or recurring world differs after a process restart')
        print(', '.join(scenarios)+' paid transfers, saved UI and two recurring boundaries agree')
