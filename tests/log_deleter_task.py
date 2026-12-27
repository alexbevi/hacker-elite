# SPDX-License-Identifier: GPL-3.0-or-later
"""Checked log-task targeting/work, diagnostic equality and fresh-process restore."""
from pathlib import Path
import copy
import json
from shutil import copytree
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he log task ') as directory:
        outputs=[]
        for name,flags in [('off',[]),('on',['--logging'])]:
            root=Path(directory)/name;root.mkdir()
            copytree(Path(__file__).parent / "fixtures/rule-packs/log-tool-reselection",
                     root / "reselection")
            model=json.loads((base/'manifest.json').read_text());pack=gameplay_pack(root/'custom')
            opening=gameplay_pack(root/'no-offers');opening['id']='org.example.log-task-opening'
            opening['requires'].append('mission-generation-v17');opening['dependencies']={'hacker-elite':model['version']}
            generation=copy.deepcopy(model['behaviors']['missions.generate']);generation['script']='scripts/generation.lua'
            opening['behaviors']={'generation':generation};opening['replacements']={'hacker-elite:missions.generate':'generation'}
            write_json(root/'no-offers/manifest.json',opening)
            (root/'no-offers/scripts/generation.lua').write_text('return {initialize=function()return nil end,generate=function()return nil end,'
                'next_deadline=function(d,initial)return initial and d or d+43200 end,'
                'computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,'
                'file_completed=function()return "declined" end}')
            pack['requires'].append('log-deleter-v1');pack['dependencies']={'hacker-elite':model['version']}
            declaration=copy.deepcopy(model['behaviors']['tasks.log-deleter']);declaration['script']='scripts/flow.lua'
            pack['behaviors']={'deleter':declaration};pack['replacements']={'hacker-elite:tasks.log-deleter':'deleter'}
            write_json(root/'custom/manifest.json',pack)
            source=behavior_script(base, 'tasks.log-deleter').read_text().replace('slot,60,0','slot,2,0').replace('"Unknown"','"Alternate"')
            (root/'custom/scripts/flow.lua').write_text(source)
            gameplay_pack(root/'current-custom')
            write_json(root/'current-custom/manifest.json',pack)
            (root/'current-custom/scripts/flow.lua').write_text('''return {
              target=function(version,slot) host.publish(0,slot,0,1,0,0,"admitted"); return nil end,
              advance=function(version,units,connected)
                host.copy(0,1,host.date(0),-7)
                host.set_data(0,1,"")
                host.copy(2,0,host.date(2),1)
                host.set_data(2,0,"")
                host.clear(1)
                host.shift(1)
                host.shift(2)
                host.set_data(2,1,"moved")
                host.resize(3)
                host.random(1,3)
                host.publish(3,0,0,1,1,0,"modified")
                return nil
              end
            }''')
            result=subprocess.run([str(binary),str(data),str(base),str(root),*flags],capture_output=True,text=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert all(private not in result.stderr for private in ['log-task-private-marker','evidence-private-marker','payload-private-marker','third-private-marker','ordinary-private-key','private-bank-password'])
            outputs.append(result.stdout)
            if flags:
                assert 'Log deletion target' in result.stderr and 'outcome=admitted' in result.stderr
                assert 'Log deletion edit committed' in result.stderr and 'bank-changed=1' in result.stderr
                failure, = [line for line in result.stderr.splitlines() if 'code=log-deleter.host-limit' in line]
                reference = failure.split('ref=', 1)[1].split()[0]
                assert 'Log Deleter selected-rule' in failure and 'detail=host count 513 exceeds world limit 512' in failure
                assert any('Log deletion target' in line and 'outcome=admitted' in line and f'ref={reference}' in line
                           for line in result.stderr.splitlines())
                assert 'reason=proxy' in result.stderr and 'Log deletion interrupted' in result.stderr
                assert 'trigger=log-target' in result.stderr
            for checkpoint in ['version-1','version-4','custom-world','current-version-1','current-version-4']:
                restored=subprocess.run([str(binary),str(data),str(base),str(root),checkpoint],capture_output=True,text=True,timeout=90)
                assert restored.returncode==0,restored.stderr
        assert outputs[0]==outputs[1],'Tracing configuration changed task state, evidence or RNG'
        print(outputs[0],end='');print('Log task logging equality and fresh-process restore passed')
