# SPDX-License-Identifier: GPL-3.0-or-later
"""Full active-caught effects through the checked world publisher."""
import copy
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from archive_probe import archive
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__=='__main__':
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='he active caught é ') as folder:
        root=Path(folder);dataset=root/'dataset';dataset.mkdir()
        for name in ['data','graphics','loading','sounds','music','fonts']:
            entries=[('data/wordlist.txt',b'amber birch cedar dawn ember')] if name=='data' else []
            (dataset/(name+'.dat')).write_bytes(archive(entries))
        model=json.loads((base/'manifest.json').read_text())
        for name,target,feature,source in [
            ('projected','world.security','world-security-v10',behavior_script(base, 'world.security').read_text().replace('host.computer(host.computer_type(), host.trace_speed(), host.trace_action())','host.computer(host.computer_type(), host.trace_speed(), 1)')),
            ('no-admission','world.caught-immediate','caught-immediate-v2',behavior_script(base, 'world.caught-immediate').read_text().replace('return status == 0','return false')),
            ('omitted','world.caught-response','caught-response-v3',behavior_script(base, 'world.caught-response').read_text().replace('if action & 1 ~= 0 and host.target_matches() then host.disconnect() end','if false then host.disconnect() end')),
            ('forced','world.caught-response','caught-response-v3',behavior_script(base, 'world.caught-response').read_text().replace('if action & 1 ~= 0 and host.target_matches() then','if host.target_matches() then')),
            ('late','world.caught-legal','caught-legal-v1',behavior_script(base, 'world.caught-legal').read_text().replace('return nil','error("active-caught-private")')),
            ('skipped-flow', 'world.active-trace-consequences', None, 'return {run=function() return nil end}'),
            ('partial-flow', 'world.active-trace-consequences', None, """return {run=function()
                assert(host.caught_allowed())
                host.apply_prefix()
                host.apply_connection()
                return nil
            end}"""),
        ]:
            path=root/name;m=gameplay_pack(path);m['id']='org.example.active-'+name
            if feature:
                m['requires'].append(feature)
            m['dependencies']={'hacker-elite':model['version']}
            d=copy.deepcopy(model['behaviors'][target]);d['script']='scripts/flow.lua'
            m['behaviors']={'rule':d};m['replacements']={'hacker-elite:'+target:'rule'}
            write_json(path/'manifest.json',m);(path/'scripts/flow.lua').write_text(source)
        outputs=[]
        for name,flags in [('on',['--logging']),('off',[])]:
            result=subprocess.run([str(binary),str(data),str(base),str(root),name,*flags],capture_output=True,text=True,timeout=360)
            assert result.returncode==0,result.stderr
            assert all(secret not in result.stderr for secret in ['active-caught-private','ordinary-private-key']),result.stderr
            assert len(result.stdout.splitlines())==35 and all(re.fullmatch(r'[0-9a-f]{64}',line) for line in result.stdout.splitlines()),result.stdout
            if flags:
                assert 'Active trace caught' in result.stderr and 'progress=1/1' in result.stderr,result.stderr
                assert 'Player passive disconnect' not in result.stderr,result.stderr
                assert re.search(r'action=31 fines-added=1 .*legal-requests=4 .*immediate=.*response=.*legal=',result.stderr),result.stderr
            else:assert not result.stderr,result.stderr
            outputs.append(result.stdout)
        assert outputs[0]==outputs[1],outputs
    print('Active action masks, unconditional/repeated admission, selected effects, rollback, saved results and logging equality passed')
