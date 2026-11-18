# SPDX-License-Identifier: GPL-3.0-or-later
"""Saved daily fine phase, checked publication and changed-provider continuation."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

if __name__=='__main__':
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he fine phase é ') as directory:
        root=Path(directory);model=json.loads((base/'manifest.json').read_text())
        expiry=(base/'scripts/fine_expiry.lua').read_text();failure=(base/'scripts/fine_failure.lua').read_text()
        def pack(name,flow=None,failed=None):
            path=root/name;m=gameplay_pack(path);m['id']='org.example.'+name;m['dependencies']={'org.hackerelite.base':model['version']}
            m['requires']+=['fine-expiry-v2','fine-failure-v1'];m['behaviors']={};m['replacements']={}
            for key,source in [('missions.fine-expiry',flow),('missions.fine-failure',failed)]:
                if source is None:continue
                behavior=key.split('.')[-1];d=copy.deepcopy(model['behaviors'][key]);d['script']='scripts/'+behavior+'.lua'
                m['behaviors'][behavior]=d;m['replacements']['org.hackerelite.base:'+key]=behavior
                (path/d['script']).write_text(source)
            write_json(path/'manifest.json',m);return path
        def run(mode,path=None,home=None):
            home=home or root/mode;home.mkdir(exist_ok=True)
            command=[str(binary),str(data),str(base),str(home),mode]+([str(path)] if path else [])
            result=subprocess.run(command,text=True,capture_output=True,timeout=180)
            assert result.returncode==0,(mode,result.stdout,result.stderr)
            assert 'fine-schedule-private' not in result.stdout+result.stderr
            if mode in ['dispatch','custom']:
                assert result.stderr.count('Fine expiry published ')==1,result.stderr
                assert result.stderr.count('Fine expiry committed id=')==2,result.stderr
                assert 'removed=2 legal-requests=4' in result.stderr,result.stderr
                assert ('org.example.phase-cadence' if mode=='custom' else 'org.hackerelite.base') in result.stderr
            else:assert 'Fine expiry published' not in result.stderr,result.stderr
        run('phase')
        run('disabled',pack('phase-disabled',expiry.replace('return new_world and now or now+1440*60','return 0')))
        run('init-error',pack('phase-init-error',expiry.replace('return new_world and now or now+1440*60','error("fine-schedule-private")')))
        for index,expression in enumerate(['-1','4294967296','now/1','nil','host.mission_count()']):
            run('init-error',pack('phase-invalid-'+str(index),expiry.replace('return new_world and now or now+1440*60','return '+expression)))
        home=root/'saved';run('dispatch',home=home)
        changed=pack('phase-changed',expiry.replace('return new_world and now or now+1440*60','error("fine-schedule-private")'),failure.replace('local terminal','error("fine-schedule-private");local terminal'))
        run('restart',changed,home)
        run('custom',pack('phase-cadence',expiry.replace('previous+1440*60','previous+123')))
        for index,source in enumerate([
            expiry.replace('return previous+1440*60','error("fine-schedule-private")'),
            expiry.replace('return previous+1440*60','return previous'),
            expiry.replace('host.fail(i)','host.fail(i);error("fine-schedule-private")'),
        ]):run('failure',pack('phase-late-'+str(index),source),root/('failure-'+str(index)))
        run('failure',pack('phase-child-late',failed=failure.replace('local terminal','if amount==501 then error("fine-schedule-private") end;local terminal')),root/'child-failure')
        print('Daily phase, native order, strict dispatch, rollback, diagnostics, two-pass cadence and fresh-process continuation passed')
