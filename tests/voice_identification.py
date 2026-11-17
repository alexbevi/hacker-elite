# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected native voice identity and unsupported publication boundaries."""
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
    custom = '''return {authenticate=function(name)
if not host.administrator_known() then host.grant('Lua Unknown',3)
elseif name~=host.administrator_name() then host.grant('Lua Voice é',7)
else host.deny() end;return nil end}'''
    variants = {'custom': custom, 'fresh': 'local n=0;return {authenticate=function(name)n=n+1;host.grant(name,n);return nil end}',
                'unknown-read': 'return {authenticate=function(name)host.grant(host.administrator_name(),1);return nil end}',
                'module-error': 'error("voice-private-marker")', 'module-host': 'host.administrator_known();' + custom}
    for name, body in {
        'duplicate': 'host.grant("pending",1);host.deny()',
        'missing': '', 'wrong-result': 'host.deny();return true',
        'late-error': 'host.grant("pending",1);error(host.administrator_name())',
        'account-host': 'host.account_code(0)', 'world-write': 'host.set_administrator(0,"changed")',
        'bad-name': 'host.grant("",1)', 'bad-utf8': 'host.grant(string.char(255),1)',
        'bad-nul': 'host.grant(string.char(0),1)', 'bad-level': 'host.grant("invalid",-1)',
        'budget': 'host.grant("pending",1);while true do end',
    }.items():
        variants[name] = 'return {authenticate=function(name) do ' + body + ';end;return nil end}'
    for name in ['feature', 'schema', 'arguments', 'result', 'extra', 'no-gameplay']: variants[name] = custom
    for name, source in variants.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('voice-identification-v1')
        if name == 'no-gameplay': manifest['requires'].remove('behaviors-v1')
        declaration = copy.deepcopy(model['behaviors']['world.voice-identification'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'arguments': declaration['exports']['authenticate']['arguments'] = []
        if name == 'result': declaration['exports']['authenticate']['result'] = 'boolean'
        if name == 'extra': declaration['exports']['extra'] = declaration['exports']['authenticate']
        manifest['behaviors'] = {'voice': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.voice-identification': 'voice'}
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite voice identification ') as directory:
        root = Path(directory); fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], capture_output=True, text=True, timeout=120)
        assert 'voice-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='', flush=True)
        assert result.returncode == 0, result.stderr
