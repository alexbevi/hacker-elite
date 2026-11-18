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
    definitions = {
        'ratings': ('world.actor-ratings', 'actor-ratings-v1', '''
for _,field in ipairs({'uplink','neuromancer','credit','uplink_score','neuromancer_score'}) do
 if not host.known(field) then host.set(field,visits) end
end
return nil'''),
        'connections': ('world.actor-connections', 'actor-connections-v1', '''
host.connection(visits,visits)
if host.local_host_known() then host.hop(host.local_host()) end
return nil'''),
        'incoming': ('world.incoming-mail', 'incoming-mail-v1', 'return visits==1'),
    }
    failures = {
        'policy-error': 'error("history-private-marker")',
        'policy-module': 'return true',
        'policy-budget': 'while true do end',
        'policy-heap': 'local t={};while true do t[#t+1]=string.rep("x",1000000) end',
        'policy-calls': 'for i=1,10000 do host.debug("mission",3,"policy") end;return true',
        'policy-host': 'return host.known("credit")',
        'policy-result': 'return "wrong"',
        'policy-signature': 'return true',
        'policy-feature': 'return true',
    }
    for name in ('keep', 'legacy', 'per-actor', *failures, 'late-policy-error'):
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = 'org.example.actor-history'
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['behaviors'] = {}
        manifest['replacements'] = {}
        if name not in ('legacy', 'policy-feature'):
            manifest['requires'].append('actor-history-preservation-v1')
        for key, (target, feature, preparation) in definitions.items():
            manifest['requires'].append(feature)
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['exports'].pop('preserve_history', None)
            declaration['script'] = f'scripts/{key}.lua'
            for operation, entry in declaration['exports'].items():
                entry['function'] = operation
            if name != 'legacy':
                declaration['exports']['preserve_history'] = {
                    'function': 'preserve_history', 'arguments': [], 'result': 'boolean'}
            if name == 'policy-signature' and key == 'ratings':
                declaration['exports']['preserve_history']['arguments'] = ['string']
            manifest['behaviors'][key] = declaration
            manifest['replacements'][f'org.hackerelite.base:{target}'] = key
            policy = 'return true' if name == 'keep' else 'return false'
            if name in failures and key == 'ratings':
                policy = failures[name]
            if name == 'late-policy-error' and key == 'incoming':
                policy = 'error("history-private-marker")'
            if name == 'keep':
                preparation = 'error("history-private-marker")'
            entries = [
                'prepare=function(kind) visits=visits+1;assert(visits==1);' + preparation + ' end',
                'consume=function() return true end' if key == 'incoming'
                else 'create=function() error("history-private-marker") end',
            ]
            if name != 'legacy':
                entries.append('preserve_history=function() visits=visits+100;' + policy + ' end')
            source = 'local visits=0\nreturn {' + ',\n'.join(entries) + '}\n'
            if name == 'policy-module' and key == 'ratings':
                source = 'error("history-private-marker");\n' + source
            (folder / declaration['script']).write_text(source)
        write_json(folder / 'manifest.json', manifest)


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he actor history ') as directory:
        root = Path(directory)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)],
                                capture_output=True, text=True, timeout=120)
        assert 'history-private-marker' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        trace = result.stderr.split('HISTORY_PRESERVATION_BEGIN\n', 1)[1].split('HISTORY_PRESERVATION_END\n', 1)[0]
        ready = [line for line in trace.splitlines() if 'VM ready ' in line]
        assert len(ready) == 3, ready
        for target in ('world.actor-ratings', 'world.actor-connections', 'world.incoming-mail'):
            assert sum(f'behavior=org.hackerelite.base:{target} ' in line for line in ready) == 1, ready
        print(result.stdout, end='')
