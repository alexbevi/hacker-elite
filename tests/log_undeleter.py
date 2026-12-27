# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected recovery rules against an independent native per-unit oracle."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
sys.path.insert(0, str(Path(__file__).parent/'fixtures'))
from log_undeleter_oracle import OUTCOMES, chunked_vectors, vectors


def sync_lua_vectors(cases, *, write=False):
    path = Path(__file__).parent / 'lua/game/software/log_undeleter_test.lua'
    start, end = '-- Oracle vectors begin.\n', '-- Oracle vectors end.\n'
    before, rest = path.read_text(encoding='utf-8').split(start, 1)
    current, after = rest.split(end, 1)

    def lua(value):
        if isinstance(value, bool):
            return 'true' if value else 'false'
        if isinstance(value, (list, tuple)):
            return '{' + ', '.join(map(lua, value)) + '}'
        return json.dumps(value)

    def row(case):
        target = case['operation'] == 'target'
        slot = case['value'] if target else case['work'][1]
        bank, expected = case['bank'], case['expected']
        paired = 0 <= slot < len(bank) and all(record is not None for record in bank[slot])
        result = [*expected['work'], OUTCOMES[expected['outcome']]]
        return lua([case['work'], case['version'], case['value'], case['connected'], paired,
                    result, expected['samples']])

    suites = {
        'admission': [case for case in cases if case['operation'] == 'target'],
        'work': [case for case in cases if case['operation'] == 'advance'],
        'chunked': list(chunked_vectors(cases[0]['bank'])),
    }
    generated = ''.join(f'local {name}_vectors = {{\n' + ''.join(f'  {row(case)},\n' for case in suite)
                        + '}\n' for name, suite in suites.items())
    if write:
        path.write_text(before + start + generated + end + after, encoding='utf-8')
    else:
        assert current == generated, 'Run python3 tests/log_undeleter.py --write-lua-vectors'


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    default = behavior_script(base, 'tasks.log-undeleter').read_text()
    scripts = {
        'custom': default.replace('slot,60,0', 'slot,2,0'),
        'suppress': 'return {target=function() end,advance=function() host.publish(1,0,60,59,"unchanged");return nil end}',
        'fresh': 'local n=0;return {target=function() n=n+1;host.publish(0,0,n,0,"admitted");return nil end,advance=function() end}',
        'module-host': 'host.restore();'+default,
        'target-restore': 'return {target=function() host.restore() end,advance=function() end}',
    }
    for name, body in {
        'missing': '',
        'duplicate': 'host.publish(1,0,60,59,"unchanged");host.publish(1,0,60,59,"unchanged")',
        'invalid-phase': 'host.publish(3,0,60,59,"unchanged")',
        'invalid-slot': 'host.publish(1,4096,60,59,"unchanged")',
        'invalid-counter': 'host.publish(1,0,-1,59,"unchanged")',
        'invalid-outcome': 'host.publish(1,0,60,59,"private")',
        'late-error': 'host.restore();host.publish(2,0,60,60,"restored");error("log-undeleter-private-marker")',
        'restore-twice': 'host.restore();host.restore()',
        'caught-restore-twice': 'host.restore();pcall(host.restore);host.publish(2,0,60,60,"restored")',
        'forged-restored': 'host.publish(2,0,60,60,"restored")',
        'retarget': 'host.publish(1,1,60,59,"unchanged")',
        'post-publish': 'host.publish(1,0,60,59,"unchanged");host.pair(0)',
        'sample-overflow': 'for i=1,17 do host.sample(1,0,60,59,"recovering") end',
        'budget': 'while true do end',
        'heap': 'local s=string.rep("x",64000000);error(s)',
        'wrong-result': 'host.publish(1,0,60,59,"unchanged");return true',
    }.items():
        scripts[name] = 'return {target=function() return nil end,advance=function() '+body+('' if name == 'wrong-result' else ';return nil')+' end}'
    for name in ['feature', 'schema', 'signature', 'extra-export']:
        scripts[name] = default
    for name, source in scripts.items():
        folder = root/name
        manifest = gameplay_pack(folder)
        if name != 'feature':
            manifest['requires'].append('log-undeleter-v1')
        manifest['dependencies'] = {'hacker-elite': model['version']}
        declaration = copy.deepcopy(model['behaviors']['tasks.log-undeleter'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['target']['arguments'] = ['integer']
        if name == 'extra-export': declaration['exports']['extra'] = declaration['exports']['target']
        manifest['behaviors'] = {'recovery': declaration}
        manifest['replacements'] = {'hacker-elite:tasks.log-undeleter': 'recovery'}
        write_json(folder/'manifest.json', manifest)
        (folder/'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    cases = vectors()
    if sys.argv[1:] == ['--write-lua-vectors']:
        sync_lua_vectors(cases, write=True)
        sys.exit(0)
    sync_lua_vectors(cases)
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he log recovery ') as folder:
        root = Path(folder)
        write_json(root/'baseline.json', cases[0]['bank'])
        if '--case' in sys.argv:
            cases = [cases[int(sys.argv[sys.argv.index('--case')+1])]]
        else:
            cases = [case for case in cases if case['expected']['restored'] is not None
                     or len(case['bank']) == 4096]
        write_json(root/'vectors.json', cases)
        fixtures(root, base)
        result = subprocess.run([str(binary), str(data), str(base), str(root)],
                                capture_output=True, text=True, timeout=90)
        assert 'log-undeleter-private-marker' not in result.stdout+result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
