# SPDX-License-Identifier: GPL-3.0-or-later
"""Normal financial opening, explicit legacy preparation and changed-provider restore."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from session_startup import fixtures as startup_fixtures


def fixtures(root, base):
    startup_fixtures(root, base)
    model = json.loads((base / 'manifest.json').read_text())
    custom = '''local function f(n,initial)
host.world();host.reference_current()
local t="org.hackerelite.base:world.population.identity"
host.company("Lua Opening Finance","","lua-opening-bank",3,2,-1,7,false)
host.computer("lua-opening-bank","Lua Opening Bank","Lua Opening Finance",t,t,20,30,true,1,true,8,5,9,100,true,true)
host.financial_bank("lua-opening-bank",99)
for i=0,host.person_count()-1 do
 local id=host.person_id(i)
 host.financial_account("lua-opening-bank",id,100+i,"lua-opening-secret",3,700,100)
 host.financial_person(id,initial and 13 or 17,0)
end
host.random(7,7);return nil end
return {initialize=f}'''
    for name, source in {
        'custom': custom,
        'empty': 'return {initialize=function(n,i) host.world();return nil end}',
        'module-error': 'error("financial-opening-private-marker")',
        'late-error': custom.replace('host.random(7,7);return nil', 'host.random(7,7);error("financial-opening-private-marker")'),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'].append('financial-world-v1')
        declaration = copy.deepcopy(model['behaviors']['world.financial'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'financial': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.financial': 'financial'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite financial opening ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        for mode in ['prepare', 'restart']:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                      for home in root.glob('saved-*')
                      for p in home.rglob('*') if p.is_file()}
            result = subprocess.run([str(binary), str(data), str(base), str(root), mode],
                                    capture_output=True, text=True, timeout=150)
            print(result.stdout, end='', flush=True)
            assert 'financial-opening-private-marker' not in result.stdout + result.stderr
            assert result.returncode == 0, (mode, result.returncode, result.stderr)
            if mode == 'restart':
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                                  for home in root.glob('saved-*')
                                  for p in home.rglob('*') if p.is_file()}, 'Financial opening restore wrote profiles'
