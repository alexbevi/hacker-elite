# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model=json.loads((base/'manifest.json').read_text())
    fill='for _,f in ipairs({"uplink","neuromancer","credit","uplink_score","neuromancer_score"}) do if not host.known(f) then host.set(f,({uplink=42,neuromancer=9,credit=-13,uplink_score=777,neuromancer_score=-2147483648})[f]) end end;return nil'
    custom='host.set("uplink",kind=="agent" and rank or 42);host.set("neuromancer",9);host.set("credit",-13);host.set("uplink_score",777);host.set("neuromancer_score",-2147483648);return nil'
    for name,command in {
        'custom':custom, 'module':'return nil', 'feature':'return nil', 'signature':'return nil', 'schema':'return nil',
        'key':'host.set("invented",1)', 'missing':'return nil', 'duplicate':'host.set("credit",0);host.set("credit",0)',
        'read':'host.value("credit")', 'overflow':'host.set("credit",2147483648)',
        'error':'host.set("credit",0);error("actor-rating-private-marker")',
        'budget':'while true do end', 'heap':'local t={};while true do t[#t+1]=string.rep("x",1000000) end',
        'calls':'for i=1,1000 do host.known("credit") end', 'known-write':custom, 'late':custom, 'phase':custom,
    }.items():
        folder=root/name;manifest=gameplay_pack(folder)
        manifest['dependencies']={'org.hackerelite.base':model['version']}
        if name!='feature':manifest['requires'].append('actor-ratings-v1')
        declaration=copy.deepcopy(model['behaviors']['world.actor-ratings']);declaration['script']='scripts/flow.lua'
        declaration['exports'].pop('preserve_history', None)
        declaration['exports']['create']['function']='create';declaration['exports']['prepare']['function']='prepare'
        if name=='signature':declaration['exports']['create']['arguments']=['string']
        if name=='schema':declaration['state_schema']=1
        manifest['behaviors']={'ratings':declaration};manifest['replacements']={'org.hackerelite.base:world.actor-ratings':'ratings'}
        if name == 'custom':
            # The rating fixture has a captured world without resources for new mission targets.
            manifest['requires'].append('mission-generation-v15')
            generation = copy.deepcopy(model['behaviors']['missions.generate'])
            generation['script'] = 'scripts/generation.lua'
            manifest['behaviors']['generation'] = generation
            manifest['replacements']['org.hackerelite.base:missions.generate'] = 'generation'
            source = behavior_script(base, 'missions.generate').read_text()
            initialize = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
            assert source.count(initialize) == 1
            (folder / generation['script']).write_text(source.replace(initialize, 'initialize=function() return nil end'))
        write_json(folder/'manifest.json',manifest)
        prepare=fill
        if name=='known-write':prepare='if host.known("credit") then host.set("credit",host.value("credit")) end;'+fill
        if name=='late':prepare='if kind=="person" or kind=="agent" then error("actor-rating-private-marker") end;'+fill
        if name=='phase':prepare='return host.set("credit",0)'
        source='return {create=function(kind,rank) '+command+' end,prepare=function(kind) '+prepare+' end}'
        if name=='module':source='host.known("credit");'+source
        if name=='phase':source='return {create=function(kind,rank) '+command+' end,prepare=function(kind) host.create_person();return nil end}'
        (folder/'scripts/flow.lua').write_text(source)


if __name__=='__main__':
    binary,data,base=(Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he actor ratings ') as folder:
        root=Path(folder);fixtures(root,base)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,cwd=root,timeout=150)
        assert 'actor-rating-private-marker' not in result.stdout+result.stderr
        print(result.stdout,end='')
        if result.returncode:raise RuntimeError(result.stderr)
