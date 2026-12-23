# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent criminal edit candidates and checked canonical publication."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from session_startup import fixtures as world_fixtures


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    default = behavior_script(base, 'records.criminal-edit').read_text()
    wrap = lambda code: 'return {can_edit=function(s) return true end,change=function(a,s,p,k,h,c) '+code+' end}'
    sources = {
        'custom': wrap('host.publish("allowed",true,"Lua:"..a..":"..h..":"..c);return nil'),
        'denied': wrap('host.publish("access-denied",false,"");return nil'),
        'proxy': wrap('host.publish("proxy-denied",false,"");return nil'),
        'module': 'error("criminal-edit-private-marker")',
        'late': wrap('host.publish("allowed",true,"discard");error("criminal-edit-private-marker")'),
        'budget': wrap('while true do end'),
        'missing': wrap('return nil'),
        'double': wrap('host.publish("allowed",false,"");host.publish("allowed",false,"");return nil'),
        'outcome': wrap('host.publish("invented",false,"");return nil'),
        'denied-write': wrap('host.publish("access-denied",true,"discard");return nil'),
        'discarded-text': wrap('host.publish("allowed",false,"discard");return nil'),
        'nul': wrap('host.publish("allowed",true,"a"..string.char(0));return nil'),
        'large': wrap('host.publish("allowed",true,string.rep("a",32769));return nil'),
        'return': wrap('host.publish("allowed",false,"");return false'),
        'module-host': 'host.publish("allowed",false,"");'+default,
        'controls-host': 'return {can_edit=function(s) host.publish("allowed",false,"");return true end,change=function()return nil end}',
        'controls-type': 'return {can_edit=function(s)return 1 end,change=function()return nil end}',
        'fresh': 'local n=0;local function once() n=n+1;if n~=1 then error("retained VM") end end;return {can_edit=function(s)once();return true end,change=function(a,s,p,k,h,c)once();host.publish("allowed",false,"");return nil end}',
    }
    for name in ['feature', 'schema', 'signature', 'extra', 'no-gameplay']:
        sources[name] = default
    for name, code in sources.items():
        folder = root/name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('criminal-edit-v1')
        if name == 'no-gameplay': manifest['requires'].remove('behaviors-v1')
        declaration = copy.deepcopy(model['behaviors']['records.criminal-edit'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['change']['arguments'] = ['string']
        if name == 'extra': declaration['exports']['extra'] = copy.deepcopy(declaration['exports']['can_edit'])
        manifest['behaviors'] = {'edit': declaration}
        manifest['replacements'] = {'org.hackerelite.base:records.criminal-edit': 'edit'}
        write_json(folder/'manifest.json', manifest)
        (folder/'scripts/flow.lua').write_text(code)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite criminal edit ') as directory:
        root = Path(directory)
        fixtures(root, base)
        runtime = root / 'runtime-resources'
        runtime.mkdir()
        world_fixtures(runtime, base)
        vectors = []
        for action, security, proxy, history, conviction in itertools.product(
                ['add', 'clear'], [0, 1, 2, 3, 4, 10, 2147483647], [False, True],
                [None, '', 'None', 'none', 'XNoneY', 'None\nOther', 'First\r\nSecond', 'é'], ['', 'Charge', 'None', 'é\n']):
            outcome = 'access-denied' if security >= 3 else 'proxy-denied' if proxy else 'allowed'
            result = None
            if outcome == 'allowed':
                if action == 'clear': result = 'None'
                elif history is not None: result = conviction if 'None' in history else history+'\n'+conviction
            vectors.append(dict(action=action, security=security, proxy=proxy, history=history,
                                conviction=conviction, outcome=outcome, result=result))
        write_json(root/'vectors.json', vectors)
        command = [str(binary), str(data), str(base), str(root)]
        for mode in ['prepare', 'restart']:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                      for home in root.glob('saved-*') for p in home.rglob('*') if p.is_file()}
            result = subprocess.run(command+[mode], capture_output=True, text=True, timeout=240)
            print(result.stdout, end='', flush=True)
            assert 'criminal-edit-private-marker' not in result.stdout+result.stderr
            assert result.returncode == 0, (mode, result.returncode, result.stderr)
            if mode == 'restart':
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                                  for home in root.glob('saved-*') for p in home.rglob('*') if p.is_file()}
