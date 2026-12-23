# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected bank transfer permissions and live session authority."""
import copy
import json
import re
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack, no_offers


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    no_offers(root, model)
    for name, source in {
        'allow': 'return {permits=function() return "allowed" end}',
        'deny': 'return {permits=function() return "access-denied" end}',
        'fresh': 'local calls=0; return {permits=function(level, player, proxy) calls=calls+1; '
                 'if calls==1 and level==3 and not player and not proxy then return "allowed" end; '
                 'error("transfer-access-private") end}',
        'error': 'return {permits=function() error("transfer-access-private") end}',
        'module': 'error("transfer-access-private")',
        'invalid': 'return {permits=function() return "invented" end}',
        'budget': 'return {permits=function() while true do end end}',
        'feature': 'return {permits=function() return "allowed" end}',
        'signature': 'return {permits=function() return "allowed" end}',
        'schema': 'return {permits=function() return "allowed" end}',
        'bypass': behavior_script(base, 'world.security').read_text().replace(
            'host.system_enabled(i), host.system_bypassed(i))',
            'host.system_enabled(i), host.system_type(i)==1 or host.system_bypassed(i))'),
        'security-error': re.sub(r'(local function evaluate\([^\n]*\)\n)',
            r'\1    if event=="end-trace" then error("transfer-access-private") end\n',
            behavior_script(base, 'world.security').read_text(), count=1),
        'settlement-error': 'return {evaluate=function() error("transfer-access-private") end}',
        'no-manage': behavior_script(base, 'world.authentication').read_text().replace(
            'local threshold\n', 'if operation=="bank.account.manage" then return false end\n        local threshold\n'),
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        target = 'bank.transfer-access'
        feature = 'bank-transfer-access-v1'
        if name == 'settlement-error':
            target, feature = 'bank.transfer', 'bank-transfer-v1'
        elif name == 'no-manage':
            target, feature = 'world.authentication', 'world-authentication-v10'
        elif name in ('bypass', 'security-error'):
            target, feature = 'world.security', 'world-security-v10'
        if name != 'feature': manifest['requires'].append(feature)
        rule = copy.deepcopy(model['behaviors'][target])
        rule['script'] = 'scripts/flow.lua'
        if name == 'signature': rule['exports']['permits']['arguments'] = ['integer']
        if name == 'schema': rule['state_schema'] = 1
        manifest['behaviors'] = {'rule': rule}
        manifest['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source, encoding='utf-8')


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite transfer authority ') as directory:
        root = Path(directory)
        fixtures(root, base)
        for args in [[], ['--restore']]:
            before = {p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                      for p in (root / 'persisted').glob('*') if p.is_file()}
            result = subprocess.run([str(binary), str(data), str(base), str(root), *args],
                                    capture_output=True, text=True, timeout=150)
            assert 'transfer-access-private' not in result.stdout + result.stderr
            assert result.returncode == 0, result.stderr
            print(result.stdout, end='', flush=True)
            if args:
                assert before == {p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                                  for p in (root / 'persisted').glob('*') if p.is_file()}
