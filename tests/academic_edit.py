# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected edit permissions, atomic publication and fresh-process retention."""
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
    sources = {'custom': 'return {permits=function(op,s,p) return "allowed" end}',
               'denied': 'return {permits=function(op,s,p) return "access-denied" end}',
               'proxy': 'return {permits=function(op,s,p) return "proxy-denied" end}',
               'failure': 'return {permits=function(op,s,p) error("academic-edit-private-marker") end}',
               'invalid': 'return {permits=function() return "invented" end}',
               'type': 'return {permits=function() return true end}',
               'budget': 'return {permits=function() while true do end end}',
               'host': 'return {permits=function() host.field("Other","unscoped");return "allowed" end}',
               'module': 'error("academic-edit-private-marker")',
               'fresh': 'local n=0;return {permits=function() n=n+1;if n~=1 then error("retained") end;return "allowed" end}'}
    for name in ['feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        sources[name] = sources['custom']
    for name, source in sources.items():
        folder = root / name
        m = gameplay_pack(folder)
        m['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': m['requires'].append('academic-access-v1')
        if name == 'no-gameplay': m['requires'].remove('behaviors-v1')
        d = copy.deepcopy(model['behaviors']['records.academic-access'])
        d['script'] = 'scripts/flow.lua'
        if name == 'schema': d['state_schema'] = 1
        if name == 'signature': d['exports']['permits']['arguments'] = ['string']
        if name == 'extra-export': d['exports']['extra'] = copy.deepcopy(d['exports']['permits'])
        m['behaviors'] = {'access': d}
        m['replacements'] = {'org.hackerelite.base:records.academic-access': 'access'}
        write_json(folder / 'manifest.json', m)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite academic edit ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=120)
        print(result.stdout, end='')
        assert 'academic-edit-private-marker' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        def snapshot():
            return {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                    for name in ['saved', 'custom'] for p in (root / name).rglob('*') if p.is_file()}
        before = snapshot()
        subprocess.run(command + ['restart'], check=True, timeout=120)
        assert before == snapshot(), 'Read-only edit restoration wrote files'
