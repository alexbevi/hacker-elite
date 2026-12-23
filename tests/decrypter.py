# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise selected decryption-work policy without a task, bank or retail assets."""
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
    default = behavior_script(base, 'tasks.decrypter').read_text()
    scripts = {
        'custom': default.replace('size * 90', 'size * 3').replace('version >= encrypted', 'version + 2 >= encrypted'),
        'suppress': 'return {required=function(s) return 0 end, advance=function(r,c,u,v,e) host.publish(c,"progress"); return nil end}',
        'early': 'return {required=function(s) return 99 end, advance=function(r,c,u,v,e) host.publish(0,"decrypted"); return nil end}',
        'hold': 'return {required=function(s) return 9 end, advance=function(r,c,u,v,e) host.publish(r+1,"progress"); return nil end}',
        'fail': 'return {required=function(s) return 9 end, advance=function(r,c,u,v,e) host.publish(0,"failed"); return nil end}',
        'fresh': 'local n=0; return {required=function(s) n=n+1; return n end, advance=function(r,c,u,v,e) n=n+1; host.publish(n,"progress"); return nil end}',
        'required-negative': default.replace('size * 90', '-1'),
        'required-overflow': default.replace('size * 90', '2147483648'),
        'required-type': default.replace('size * 90', '"1"'),
        'required-host': default.replace('return size * 90', 'host.publish(0,"progress"); return 1'),
        'module-host': 'host.publish(0,"progress");' + default,
    }
    for name, body in {
        'missing': 'return nil',
        'duplicate': 'host.publish(c,"progress");host.publish(c,"progress");return nil',
        'negative': 'host.publish(-1,"progress");return nil',
        'overflow': 'host.publish(2147483648,"progress");return nil',
        'unknown': 'host.publish(c,"invented");return nil',
        'outcome-type': 'host.publish(c,true);return nil',
        'result': 'host.publish(c,"progress");return true',
        'late-error': 'host.publish(c,"decrypted");error("decrypter-private-marker")',
        'random': 'host.random(0,1);host.publish(c,"progress");return nil',
        'budget': 'while true do end',
        'heap': 'local s=string.rep("x",9000000);error(s)',
    }.items():
        scripts[name] = 'return {required=function(s) return 90 end,advance=function(r,c,u,v,e) ' + body + ' end}'
    for name in ['feature', 'schema', 'signature', 'extra-export']:
        scripts[name] = default
    for name, source in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature': manifest['requires'].append('decrypter-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['tasks.decrypter'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['advance']['arguments'] = ['integer']
        if name == 'extra-export': declaration['exports']['extra'] = declaration['exports']['required']
        manifest['behaviors'] = {'decrypter': declaration}
        manifest['replacements'] = {'org.hackerelite.base:tasks.decrypter': 'decrypter'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite decryption ') as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)], cwd=root,
                                capture_output=True, text=True, timeout=90)
        assert 'decrypter-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
