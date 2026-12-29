# SPDX-License-Identifier: GPL-3.0-or-later
"""Live recovery publication, diagnostic equality and fresh-process persistence."""
import copy
import json
from pathlib import Path
from shutil import copytree
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    copytree(Path(__file__).parent / "fixtures/rule-packs/log-tool-reselection",
             root / "reselection")
    model=json.loads((base/'manifest.json').read_text())
    target = 'tasks.log-tool-reselect'
    folder = root / 'ineligible-pickup'
    invalid = gameplay_pack(folder)
    invalid['requires'].extend(['log-tool-reselect-v1', 'log-tool-reselect-v2'])
    invalid['dependencies'] = {'hacker-elite': model['version']}
    declaration = copy.deepcopy(model['behaviors'][target])
    declaration['script'] = 'scripts/pickup.lua'
    del declaration['exports']['select_pickup']['optional']
    invalid['behaviors'] = {'pickup': declaration}
    invalid['replacements'] = {f'hacker-elite:{target}': 'pickup'}
    write_json(folder / 'manifest.json', invalid)
    (folder / 'scripts/pickup.lua').write_text("""
        return {
            pickup = function() error("legacy export was called") end,
            select_pickup = function(_, finished, resetting, retired, eligible)
                return (finished or resetting) and not retired and not eligible
            end
        }
    """)
    opening=gameplay_pack(root/'no-offers');opening['id']='org.example.log-task-opening'
    opening['requires'].append('mission-generation-v17')
    opening['dependencies']={'hacker-elite':model['version']}
    generation=copy.deepcopy(model['behaviors']['missions.generate']);generation['script']='scripts/generation.lua'
    opening['behaviors']={'generation':generation};opening['replacements']={'hacker-elite:missions.generate':'generation'}
    write_json(root/'no-offers/manifest.json',opening)
    (root/'no-offers/scripts/generation.lua').write_text('return {initialize=function()return nil end,generate=function()return nil end,'
        'next_deadline=function(d,initial)return initial and d or d+43200 end,'
        'computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,'
        'file_completed=function()return "declined" end}')
    for name in ['custom','rule-error']:
        pack=gameplay_pack(root/name);pack['requires'].append('log-undeleter-v1')
        pack['dependencies']={'hacker-elite':model['version']}
        rule=copy.deepcopy(model['behaviors']['tasks.log-undeleter']);rule['script']='scripts/recovery.lua'
        pack['behaviors']={'recovery':rule};pack['replacements']={'hacker-elite:tasks.log-undeleter':'recovery'}
        write_json(root/name/'manifest.json',pack)
        source=behavior_script(base, 'tasks.log-undeleter').read_text().replace('slot,60,0','slot,2,0')
        if name=='rule-error':
            source=source.replace('local s,outcome=state(),"unchanged"',
                'host.restore();host.publish(2,0,60,60,"restored");error("recovery-private-marker");local s,outcome=state(),"unchanged"')
        (root/name/'scripts/recovery.lua').write_text(source)


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he log recovery task ') as directory:
        outputs=[]
        for name,flags in [('off',[]),('on',['--logging'])]:
            root=Path(directory)/name;root.mkdir();fixtures(root,base)
            result=subprocess.run([str(binary),str(data),str(base),str(root),*flags],capture_output=True,text=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert all(marker not in result.stderr for marker in ['recovery-private-marker','evidence-private-marker',
                'payload-private-marker','third-private-marker','ordinary-private-key','private-bank-password'])
            outputs.append(result.stdout)
            if flags:
                assert 'Log recovery target' in result.stderr and 'Log recovery edit committed' in result.stderr
                assert 'reason=proxy' in result.stderr and 'Log recovery interrupted' in result.stderr
                assert 'trigger=log-target' in result.stderr
            for checkpoint in ['computer','bank','current','custom']:
                restored=subprocess.run([str(binary),str(data),str(base),str(root),checkpoint],capture_output=True,text=True,timeout=90)
                assert restored.returncode==0,restored.stderr
        assert outputs[0]==outputs[1],'Tracing configuration changed recovery world state or RNG'
        print(outputs[0],end='');print('Recovery diagnostic equality and fresh-process persistence passed')
