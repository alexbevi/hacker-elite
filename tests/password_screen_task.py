# SPDX-License-Identifier: GPL-3.0-or-later
"""Raw PasswordScreen targeting through installed tasks and selected rules."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root,base):
    model=json.loads((base/'manifest.json').read_text())
    original=behavior_script(base, 'tasks.password-breaker').read_text()
    raw='return start(secret, difficulty, locked)'
    variants={
        'custom':(Path(__file__).parent/'fixtures/rule-packs/org.example.password-breaker/scripts/password_breaker.lua').read_text(),
        'password-error':original.replace(raw,'host.random31();error("raw-private-provider")'),
        'password-missing':original.replace(raw,'return nil'),
        'password-duplicate':original.replace(raw,'start(secret, difficulty, locked);'+raw),
        'raw-signature':original,'raw-feature':original,'raw-schema':original,
        'security-error':behavior_script(base, 'world.security').read_text().replace(
            'local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)',
            'local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)\n'
            'if event=="password-target" then error("raw-private-security") end'),
    }
    for name,source in variants.items():
        target='world.security' if name=='security-error' else 'tasks.password-breaker'
        feature='world-security-v10' if name=='security-error' else 'password-breaker-v1' if name=='raw-feature' else 'password-breaker-v2'
        folder=root/name;manifest=gameplay_pack(folder)
        manifest['dependencies']={'org.hackerelite.base':model['version']};manifest['requires'].append(feature)
        declaration=copy.deepcopy(model['behaviors'][target]);declaration['script']='scripts/flow.lua'
        if name=='raw-signature':declaration['exports']['password']['arguments']=['string']
        if name=='raw-schema':declaration['state_schema']=1
        manifest['behaviors']={'rule':declaration};manifest['replacements']={'org.hackerelite.base:'+target:'rule'}
        write_json(folder/'manifest.json',manifest);(folder/'scripts/flow.lua').write_text(source)


    folder = root / 'dictionary-slow'
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    declaration = copy.deepcopy(model['behaviors']['tasks.dictionary-hacker'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'rule': declaration}
    manifest['replacements'] = {'org.hackerelite.base:tasks.dictionary-hacker': 'rule'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/flow.lua').write_text('return {batch = function() return 1 end}')


if __name__=='__main__':
    binary,data,base=(Path(x).resolve() for x in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='hacker élite raw passwords ') as directory:
        root=Path(directory);fixtures(root,base);outputs=[]
        resources = root / 'dictionary-resources'
        resources.mkdir()
        for name in ('data', 'graphics', 'loading', 'sounds', 'music', 'fonts'):
            with zipfile.ZipFile(resources / f'{name}.dat', 'w') as archive:
                if name == 'data':
                    words = ['alpha'] * 8 + ['ordinary-private-key', 'raw-private;é'] + ['bravo'] * 70
                    archive.writestr('data/wordlist.txt', ' \t\r\n'.join(words).encode())
                else:
                    archive.writestr('fixture.txt', b'fixture')
        for name,flags in [('off',[]),('on',['--logging'])]:
            home=root/name;home.mkdir();command=[str(binary),str(data),str(base),str(home)]
            result=subprocess.run([*command,*flags],capture_output=True,text=True,timeout=180)
            assert result.returncode==0,result.stderr
            assert 'raw-private' not in result.stderr and "CODE:'" not in result.stderr,result.stderr
            if flags:assert 'trigger=password-target' in result.stderr,result.stderr
            else:assert not result.stderr,result.stderr
            outputs.append(result.stdout)
            files=lambda:{p.relative_to(home):(p.read_bytes(),p.stat().st_mtime_ns) for p in (home/'default').rglob('*') if p.is_file()}
            before=files();restart=subprocess.run([*command,'--restart'],capture_output=True,text=True,timeout=60)
            assert restart.returncode==0,restart.stderr
            assert before==files(),'Raw task restart rewrote saved bytes or timestamps'
        assert outputs[0]==outputs[1],'Trace diagnostics changed raw password work, evidence or RNG'
    print('Raw password targeting, Monitor admission, scoped publication and selected-provider restart passed')
