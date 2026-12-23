# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise selected deletion-work policy without a task, bank or retail assets."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = behavior_script(base, 'tasks.file-deleter').read_text()
    scripts = {
        'custom': default.replace('size * 9', 'size * 2 + 1').replace('completed + units', 'completed + units * 3'),
        'suppress': 'return {required=function(s) return 0 end, advance=function(r,c,u) host.publish(0,false); return nil end}',
        'early': 'return {required=function(s) return 99 end, advance=function(r,c,u) host.publish(0,true); return nil end}',
        'fresh': 'local n=0; return {required=function(s) n=n+1; return n end, advance=function(r,c,u) n=n+1; host.publish(n,false); return nil end}',
        'required-negative': default.replace('size * 9', '-1'),
        'required-overflow': default.replace('size * 9', '2147483648'),
        'required-type': default.replace('size * 9', '"1"'),
        'required-host': default.replace('return size * 9', 'host.publish(0,false); return 1'),
        'module-host': 'host.publish(0,false);' + default,
    }
    for name, body in {
        'missing': 'return nil',
        'duplicate': 'host.publish(c,false);host.publish(c,false);return nil',
        'negative': 'host.publish(-1,false);return nil',
        'overflow': 'host.publish(2147483648,false);return nil',
        'extent': 'host.publish(r+2,false);return nil',
        'flag-type': 'host.publish(c,1);return nil',
        'result': 'host.publish(c,false);return true',
        'late-error': 'host.publish(c,true);error("deleter-private-marker")',
        'random': 'host.random(0,1);host.publish(c,false);return nil',
        'budget': 'while true do end',
        'heap': 'local s=string.rep("x",9000000);error(s)',
    }.items():
        scripts[name] = 'return {required=function(s) return 9 end,advance=function(r,c,u) ' + body + ' end}'
    for name in ['feature', 'schema', 'signature', 'extra-export']:
        scripts[name] = default
    for name, source in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature': manifest['requires'].append('file-deleter-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['tasks.file-deleter'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['advance']['arguments'] = ['integer']
        if name == 'extra-export': declaration['exports']['extra'] = declaration['exports']['required']
        manifest['behaviors'] = {'deleter': declaration}
        manifest['replacements'] = {'org.hackerelite.base:tasks.file-deleter': 'deleter'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite file deletion ') as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], cwd=root,
                                capture_output=True, text=True, timeout=90)
        assert 'deleter-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
