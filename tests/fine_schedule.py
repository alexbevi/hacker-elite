# SPDX-License-Identifier: GPL-3.0-or-later
"""Saved daily fine phase, checked publication and changed-provider continuation."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__=='__main__':
    binary,data,base=map(lambda p:Path(p).resolve(),sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he fine phase é ') as directory:
        root=Path(directory);model=json.loads((base/'manifest.json').read_text())
        expiry=behavior_script(base, 'missions.fine-expiry').read_text();failure=behavior_script(base, 'missions.fine-failure').read_text()
        def pack(name,flow=None,failed=None,**limits):
            path=root/name;m=gameplay_pack(path);m['id']='org.example.'+name;m['dependencies']={'hacker-elite':model['version']}
            m['requires']+=['fine-expiry-v2','fine-expiry-indices-v1','fine-failure-v1'];m['behaviors']={};m['replacements']={}
            for key,source in [('missions.fine-expiry',flow),('missions.fine-failure',failed)]:
                if source is None:continue
                behavior=key.split('.')[-1];d=copy.deepcopy(model['behaviors'][key]);d['script']='scripts/'+behavior+'.lua';d['limits'].update(limits)
                m['behaviors'][behavior]=d;m['replacements']['hacker-elite:'+key]=behavior
                (path/d['script']).write_text(source)
            write_json(path/'manifest.json',m);return path
        def run(mode,path=None,home=None,reject=None):
            home=home or root/mode;home.mkdir(exist_ok=True)
            command=[str(binary),str(data),str(base),str(home),mode]+([str(path)] if path else [])
            result=subprocess.run(command,text=True,capture_output=True,timeout=180)
            if reject:
                assert result.returncode!=0 and reject in result.stderr,(mode,result.stderr)
                return
            assert result.returncode==0,(mode,result.stdout,result.stderr)
            assert 'fine-schedule-private' not in result.stdout+result.stderr
            if mode in ['dispatch','custom']:
                assert result.stderr.count('Fine expiry published ')==1,result.stderr
                assert result.stderr.count('Fine expiry committed id=')==2,result.stderr
                assert 'removed=2 legal-requests=4' in result.stderr,result.stderr
                assert ('org.example.phase-cadence' if mode=='custom' else 'hacker-elite') in result.stderr
            else:assert 'Fine expiry published' not in result.stderr,result.stderr
        run('phase');run('query')
        legacy_schedule = pack('legacy-schedule')
        manifest_path = legacy_schedule / 'manifest.json'
        manifest = json.loads(manifest_path.read_text())
        manifest['behaviors']['schedule'] = dict(model['behaviors']['world.schedule'], script='scripts/legacy-schedule.lua')
        manifest['behaviors']['schedule'].pop('imports', None)
        manifest['replacements']['hacker-elite:world.schedule'] = 'schedule'
        (legacy_schedule / 'scripts/legacy-schedule.lua').write_text("""return {prepare = function()
          for _, event in ipairs({"mission-generation", "security-reset", "mission-due-check", "recent-hack-check",
                                  "npc-dispatch", "offer-expiry", "loan-interest"}) do
            if host.available(event) then host.register(event) end
          end
          return nil
        end}""", encoding='utf-8')
        write_json(manifest_path, manifest)
        run('legacy-phase', legacy_schedule)
        run('disabled',pack('phase-disabled',expiry.replace('return new_world and now or now + day','return 0')))
        run('init-error',pack('phase-init-error',expiry.replace('return new_world and now or now + day','error("fine-schedule-private")')))
        for index,expression in enumerate(['-1','4294967296','now/1','nil','false','"date"','host.mission_count()']):
            run('init-error',pack('phase-invalid-'+str(index),expiry.replace('return new_world and now or now + day','return '+expression)))
        expression='return new_world and now or now + day'
        run('fixed-low',pack('phase-low',expiry.replace(expression,'return 1')))
        run('fixed-high',pack('phase-high',expiry.replace(expression,'return 4294967295')))
        run('init-instructions',pack('phase-instructions',expiry.replace(expression,'while true do end')))
        run('init-heap',pack('phase-heap',expiry.replace(expression,'local x=string.rep("x",300000);return now'),heap_bytes=262144))
        run('init-error',pack('phase-module','host.mission_count();'+expiry))
        legacy=pack('phase-old-feature',expiry);manifest=json.loads((legacy/'manifest.json').read_text())
        manifest['requires']=[r.replace('fine-expiry-v2','fine-expiry-v1') for r in manifest['requires']
                              if r != 'fine-expiry-indices-v1']
        write_json(legacy/'manifest.json',manifest);run('init-error',legacy,reject='unsupported or duplicate required feature')
        missing=pack('phase-missing-export',expiry);manifest=json.loads((missing/'manifest.json').read_text())
        manifest['behaviors']['fine-expiry']['exports'].pop('initialize')
        write_json(missing/'manifest.json',manifest);run('init-error',missing,reject='incompatible public contract')
        home=root/'saved';run('dispatch',home=home)
        changed=pack('phase-changed',expiry.replace('return new_world and now or now + day','error("fine-schedule-private")'),failure.replace('local terminal','error("fine-schedule-private");local terminal'))
        run('restart',changed,home)
        run('custom',pack('phase-cadence',expiry.replace('previous + day','previous+123')))
        for index,source in enumerate([
            expiry.replace('return previous + day','error("fine-schedule-private")'),
            expiry.replace('return previous + day','return previous'),
            expiry.replace('host.fail(i)','host.fail(i);error("fine-schedule-private")'),
        ]):run('failure',pack('phase-late-'+str(index),source),root/('failure-'+str(index)))
        run('failure',pack('phase-child-late',failed=failure.replace('local terminal','if amount==501 then error("fine-schedule-private") end;local terminal')),root/'child-failure')
        print('Daily phase, native order, strict dispatch, rollback, diagnostics, two-pass cadence and fresh-process continuation passed')
