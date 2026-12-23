# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected Proxy work, captured-system scope and failure retirement."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def fixtures(root, base, firewall=False):
    model = json.loads((base / 'manifest.json').read_text())
    title = 'firewall' if firewall else 'proxy'
    target,feature='tasks.'+title+'-disable',title+'-disable-v1'
    formula='count * (stage == "analyze" and 40 or 80)' if firewall else 'count * (stage == "analyze" and 50 or 100)'
    default = (base / model["behaviors"][target]["script"]).read_text()
    custom = '''return {required=function(s,n) return n*3 end,
advance=function(s,r,c,u,v)
host.disable(0);host.publish(c+u*2,s=="analyze" and "ready" or "failed",true);return nil end}'''
    scripts = {
        'custom': custom,
        'hold': 'return {required=function(s,n) return 0 end,advance=function(s,r,c,u,v) host.publish(r+9,"progress",false);return nil end}',
        'early': 'return {required=function(s,n) return 99 end,advance=function(s,r,c,u,v) host.publish(0,s=="analyze" and "ready" or "succeeded",false);return nil end}',
        'fresh': 'local n=0;return {required=function(s,c) n=n+1;return n end,advance=function(s,r,c,u,v) n=n+1;host.publish(n,"progress",false);return nil end}',
        'required-negative': default.replace(formula, '-1'),
        'required-overflow': default.replace(formula, '2147483648'),
        'required-type': default.replace(formula, '"1"'),
        'required-host': default.replace('return count *', 'host.system_count();return count *'),
        'module-host': 'host.system_count();' + default,
    }
    for name, body in {
        'missing': 'return nil',
        'duplicate': 'host.publish(c,"progress",false);host.publish(c,"progress",false);return nil',
        'negative': 'host.publish(-1,"progress",false);return nil',
        'overflow': 'host.publish(2147483648,"progress",false);return nil',
        'unknown': 'host.publish(c,"invented",false);return nil',
        'wrong-stage': 'host.publish(c,"ready",false);return nil',
        'trace-type': 'host.publish(c,"progress",1);return nil',
        'result': 'host.publish(c,"progress",false);return true',
        'bad-index': 'host.disable(99);host.publish(c,"failed",false);return nil',
        'negative-index': 'host.system_type(-1);return nil',
        'duplicate-disable': 'host.disable(0);host.disable(0);return nil',
        'after-publish': 'host.publish(c,"progress",false);host.disable(0);return nil',
        'query-after-publish': 'host.publish(c,"progress",false);host.system_count();return nil',
        'late-error': 'host.disable(0);host.publish(c,"failed",true);error("proxy-private-marker")',
        'random': 'host.random(0,1);return nil',
        'bank': 'host.bank("target",1);return nil',
        'ux': 'host.present("success");return nil',
        'budget': 'while true do end',
        'heap': 'local s=string.rep("x",9000000);error(s)',
    }.items():
        scripts[name] = 'return {required=function(s,n) return 100 end,advance=function(s,r,c,u,v) ' + body + ' end}'
    for name in ['feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        scripts[name] = default
    for name, source in scripts.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature': manifest['requires'].append(feature)
        if name == 'no-gameplay': manifest['requires'].remove('behaviors-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['advance']['arguments'] = ['integer']
        if name == 'extra-export': declaration['exports']['extra'] = declaration['exports']['required']
        manifest['behaviors'] = {'proxy': declaration}
        manifest['replacements'] = {'org.hackerelite.base:'+target: 'proxy'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    firewall='--firewall' in sys.argv
    with tempfile.TemporaryDirectory(prefix='hacker élite proxy work ') as directory:
        root = Path(directory)
        fixtures(root, base, firewall)
        result = subprocess.run([str(binary), str(data), str(base), str(root), *(["--firewall"] if firewall else [])], cwd=root,
                                capture_output=True, text=True, timeout=90)
        assert 'proxy-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
