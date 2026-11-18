# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    custom = 'host.connection(255,-2147483648);host.hop(host.host_address(0));host.hop(host.host_address(0));return nil'
    bodies = {
        'custom': custom, 'fill': custom, 'module': 'return nil', 'feature': custom,
        'signature': custom, 'schema': custom, 'omit': 'return nil',
        'double': 'host.connection(0,0);host.connection(0,0)',
        'hop-first': 'host.hop(host.local_host())',
        'trace-negative': 'host.connection(-1,0)', 'trace-large': 'host.connection(256,0)',
        'cursor-low': 'host.connection(0,-2147483649)', 'cursor-high': 'host.connection(0,2147483648)',
        'host-low': 'host.host_address(-1)', 'host-high': 'host.host_address(host.host_count())',
        'unknown-hop': 'host.connection(0,0);host.hop("unavailable-host")',
        'hops': 'host.connection(0,0);for i=1,257 do host.hop(host.host_address(0)) end',
        'limit': 'host.connection(0,0);for i=1,256 do host.hop(host.host_address(0)) end;return nil',
        'inventory': 'host.connection(0,2147483647);for i=host.host_count()-1,0,-1 do host.hop(host.host_address(i)) end;return nil',
        'error': 'host.connection(0,0);error("actor-connection-private-marker")',
        'late': 'if kind=="person" then error("actor-connection-private-marker") end;' + custom,
        'fresh': 'n=n+1;host.connection(n,n);return nil',
        'budget': 'while true do end',
        'heap': 'local t={};while true do t[#t+1]=string.rep("x",1000000) end',
        'calls': 'for i=1,2000 do host.host_count() end',
        'bad-return': 'host.connection(0,0);return 1',
        'mailbox': 'assert(kind=="mailbox");host.connection(0,0);host.hop(host.local_host());return nil',
    }
    for name, body in bodies.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('actor-connections-v1')
        declaration = copy.deepcopy(model['behaviors']['world.actor-connections']); declaration['script'] = 'scripts/flow.lua'
        declaration['exports'].pop('preserve_history', None)
        if name == 'signature': declaration['exports']['prepare']['arguments'] = []
        if name == 'schema': declaration['state_schema'] = 1
        manifest['behaviors'] = {'rule': declaration}; manifest['replacements'] = {'org.hackerelite.base:world.actor-connections': 'rule'}
        write_json(folder / 'manifest.json', manifest)
        # Only fill/fresh/late replace preparation; the other variants preserve old history.
        prepare = body if name in ('fill', 'fresh', 'late') else 'return nil'
        prefix = 'host.connection(0,0);' if name == 'module' else ''
        (folder / 'scripts/flow.lua').write_text(prefix + 'local n=0;return {create=function(kind) ' + body +
            ' end,prepare=function(kind) ' + prepare + ' end}')
    factory = '''host.world();host.capture_naming_pools("","","")
local id=host.person("Created actor",30,"10.20.30.40","10.20.30.40","10.20.30.41",0,0,true)
if kind=="agent" then host.agent(id,"Selected alias",4) end
host.person_status(id,0);return id'''
    for name in ['factory', 'factory-agent', 'factory-failure', 'administration-failure']:
        folder=root/name; manifest=gameplay_pack(folder)
        manifest['dependencies']={'org.hackerelite.base':model['version']}
        manifest['requires'].append('person-factory-v1')
        declaration=copy.deepcopy(model['behaviors']['world.person-factory']);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'factory':declaration};manifest['replacements']={'org.hackerelite.base:world.person-factory':'factory'}
        (folder/'scripts/flow.lua').write_text('return {create=function(kind) '+factory+' end}')
        if name!='factory':
            manifest['requires'].append('actor-connections-v1')
            declaration=copy.deepcopy(model['behaviors']['world.actor-connections']);declaration['script']='scripts/connection.lua'
            declaration['exports'].pop('preserve_history', None)
            manifest['behaviors']['connection']=declaration;manifest['replacements']['org.hackerelite.base:world.actor-connections']='connection'
            body='while true do end' if name in ('factory-failure','administration-failure') else 'assert(kind=="agent");host.connection(17,23);return nil'
            (folder/'scripts/connection.lua').write_text('return {create=function(kind) '+body+' end,prepare=function(kind) return nil end}')
        if name=='administration-failure':
            manifest['requires'].append('company-administrators-v2')
            declaration=copy.deepcopy(model['behaviors']['world.company-administrators']);declaration['script']='scripts/administration.lua'
            manifest['behaviors']['administration']=declaration;manifest['replacements']['org.hackerelite.base:world.company-administrators']='administration'
            (folder/'scripts/administration.lua').write_text('return {initialize=function() host.create_person();return nil end}')
        write_json(folder/'manifest.json',manifest)


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he actor connections ') as directory:
        root=Path(directory);fixtures(root,base)
        result=subprocess.run([str(binary),str(data),str(base),str(root)],capture_output=True,text=True,timeout=210)
        assert 'actor-connection-private-marker' not in result.stdout+result.stderr
        print(result.stdout,end='')
        if result.returncode: raise RuntimeError(result.stderr)
