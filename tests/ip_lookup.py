# SPDX-License-Identifier: GPL-3.0-or-later
"""Native lookup task transitions, checked discovery and saved reopening."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    model=json.loads((base/'manifest.json').read_text());folder=root/'no-offers'
    pack=gameplay_pack(folder);pack['id']='org.example.lookup-opening'
    pack['requires'].append('mission-generation-v18');pack['dependencies']={'org.hackerelite.base':model['version']}
    rule=copy.deepcopy(model['behaviors']['missions.generate']);rule['script']='scripts/generation.lua'
    pack['behaviors']={'generation':rule};pack['replacements']={'org.hackerelite.base:missions.generate':'generation'}
    write_json(folder/'manifest.json',pack)
    (folder/'scripts/generation.lua').write_text('return {initialize=function()return nil end,generate=function()return nil end,'
        'next_deadline=function(d,initial)return initial and d or d+43200 end,'
        'computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,'
        'file_completed=function()return "declined" end}')

    folder = root / 'probe-custom'
    pack = gameplay_pack(folder)
    pack['id'] = 'org.example.probe-custom'
    pack['dependencies'] = {'org.hackerelite.base': model['version']}
    pack['requires'].append('ip-probe-v1')
    rule = copy.deepcopy(model['behaviors']['tools.ip-probe'])
    rule['script'] = 'scripts/probe.lua'
    pack['behaviors'] = {'probe': rule}
    pack['replacements'] = {'org.hackerelite.base:tools.ip-probe': 'probe'}
    write_json(folder/'manifest.json', pack)
    (folder/'scripts/probe.lua').write_text('return {delay=function() return 2 end, '
        'cooldown=function() return 0 end, detail=function() return 1 end}')


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he lookup ') as directory:
        outputs=[]
        for name,flags in [('off',[]),('on',['--logging'])]:
            root=Path(directory)/name;root.mkdir();fixtures(root,base)
            result=subprocess.run([str(binary),str(data),str(base),str(root),*flags],capture_output=True,text=True,timeout=150)
            assert result.returncode==0,result.stderr
            assert 'ip-lookup-private-marker' not in result.stdout+result.stderr
            outputs.append(result.stdout)
            if flags:assert 'IP lookup published' in result.stderr
            restored=subprocess.run([str(binary),str(data),str(base),str(root),'--resume'],capture_output=True,text=True,timeout=90)
            assert restored.returncode==0,restored.stderr
        assert outputs[0]==outputs[1],'Diagnostics changed lookup worlds or RNG'
        print('19 lookup cases, diagnostic equality and fresh-process discovery retention passed')
