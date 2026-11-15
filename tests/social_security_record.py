# SPDX-License-Identifier: GPL-3.0-or-later
"""Social fields and five-draw state against an independent integer reference."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def expected(seed, age):
    state = seed

    def draw(count):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0xffffffff) % count

    month, day = draw(12) + 1, draw(28) + 1
    social = draw(99999999) + 10000000
    marriage = ['Single', 'Married', 'Seperated', 'Divorced', 'Widowed'][draw(5)]
    status = ['Employed', 'Un-Employed', 'Student', 'Self-Employed', 'Deceased'][draw(5)]
    return {'seed': seed, 'age': age, 'after': state, 'fields': {
        'Name': "Zoë O'Connor", 'D.O.B': f'{day} - {month} - {2010 - age}',
        'Social Security': str(social), 'Marital Status': marriage, 'Personal Status': status}}


def vectors():
    result = [expected(seed, [0, 1, 21, 79, 150][seed % 5]) for seed in range(1, 129)]
    result += [expected(seed, age) for seed in [0xffffffff, 0x80000000, 12345] for age in [0, 150]]
    fields = [row['fields'] for row in result]
    assert len({(f['Marital Status'], f['Personal Status']) for f in fields}) == 25
    assert {len(f['Social Security']) for f in fields} == {8, 9}
    dates = [tuple(map(int, f['D.O.B'].split(' - '))) for f in fields]
    assert {day for day, _, _ in dates} >= {1, 28}
    assert {month for _, month, _ in dates} == set(range(1, 13))
    return result


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = (base / 'scripts/social_security_record.lua').read_text()
    sources = {
        'custom': '''local function f(n,a)
host.field("Name",n);host.field("Personal Status","Lua status "..tostring(a));
host.field("Extra","Résumé\\r\\n");host.field("Empty","");host.random(7,7);return nil
end
return {generate=f,registered=function(n) return f(n,99) end}''',
        'minimal': 'local function f(n) host.field("Name",n);return nil end;return {generate=f,registered=f}',
        'fresh': 'local count=0;local function f(n) count=count+1;host.field("Name",n);host.field("Count",tostring(count));return nil end;return {generate=f,registered=f}',
    }
    for name, body in {
        'module-host': 'host.field("Name","module")',
        'module-random': 'host.random(1,1)',
    }.items():
        sources[name] = body + '\n' + default
    for name, body in {
        'random31': 'host.random31()',
        'math': 'host.ext_integer(1)',
        'bank': 'host.bank("653.76.235.432",1)',
        'late-error': 'host.field("Name",n);host.random(1,2);error("social-private-marker")',
        'wrong-person': 'host.field("Name","Another person");return nil',
        'budget': 'while true do end',
    }.items():
        sources[name] = 'local function f(n) ' + body + ' end;return {generate=f,registered=f}'
    for name in ['feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        sources[name] = default
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature':
            manifest['requires'].append('social-security-record-v1')
        if name == 'no-gameplay':
            manifest['requires'].remove('behaviors-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['records.social-security'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema':
            declaration['state_schema'] = 1
        if name == 'signature':
            declaration['exports']['generate']['arguments'] = ['string']
        if name == 'extra-export':
            declaration['exports']['extra'] = declaration['exports']['registered']
        manifest['behaviors'] = {'social': declaration}
        manifest['replacements'] = {'org.hackerelite.base:records.social-security': 'social'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite social records ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'vectors.json', vectors())
        result = subprocess.run([str(binary), str(data), str(base), str(root)], cwd=root,
                                capture_output=True, text=True, timeout=120)
        assert 'social-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
