# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected NPC/Player settlement and atomic canonical money/log candidates."""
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
    for name, source in {
        'allow': 'return {evaluate=function() return "transferred" end}',
        'deny': 'return {evaluate=function() return "refused" end}',
        'unsupported': 'return {evaluate=function() return "unsupported" end}',
        'facts': '''return {evaluate=function(amount, world, source, destination, from, to, from_logs, to_logs)
            if amount==17 and world and source and destination and from==1000 and to==0 and from_logs and to_logs then
                return "transferred" end
            return "unsupported" end}''',
        'error': 'return {evaluate=function() error("private-bank-transfer-marker") end}',
        'module': 'error("private-bank-transfer-marker")',
        'invalid': 'return {evaluate=function() return "invented" end}',
        'budget': 'return {evaluate=function() while true do end end}',
        'feature': 'return {evaluate=function() return "transferred" end}',
        'signature': 'return {evaluate=function() return "transferred" end}',
        'schema': 'return {evaluate=function() return "transferred" end}',
    }.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature':
            manifest['requires'].append('bank-transfer-v1')
        declaration = copy.deepcopy(model['behaviors']['bank.transfer'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'signature':
            declaration['exports']['evaluate']['arguments'] = ['integer']
        if name == 'schema':
            declaration['state_schema'] = 1
        manifest['behaviors'] = {'settlement': declaration}
        manifest['replacements'] = {'org.hackerelite.base:bank.transfer': 'settlement'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite transfer ') as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)],
                                capture_output=True, text=True, timeout=90)
        assert 'private-bank-transfer-marker' not in result.stdout + result.stderr
        print(result.stdout, end='', flush=True)
        assert result.returncode == 0, result.stderr
