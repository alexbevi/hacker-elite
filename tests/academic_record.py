# SPDX-License-Identifier: GPL-3.0-or-later
"""Academic fields/RNG against an independent binary80/binary32 reference."""
import copy
from fractions import Fraction as F
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from extended_float import rounded
from gameplay_pack_fixture import gameplay_pack


def expected(seed, age):
    state = seed

    def draw(low, high):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return low + ((state * 0xDEADBF03) & 0xffffffff) % (high - low + 1)

    def e(value):
        return rounded(F(value), 64)

    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            last = e(total + F(draw(0, 0x7fffffff), 1 << 31))
            total = rounded(last, 24, -126)
        value = e(e(e(F(variation, 3)) * e(last - 6)) + mean)
        return max(F(mean - variation), min(F(mean + variation), value))

    def random(count):
        if count == 0:
            draw(0, 0x7fffffff)
            return -1
        return draw(0, count - 1)

    ability = int(normal(50, 50))
    fields = {'Name': "Zoë O'Connor", 'IQ': str(ability + 50),
              'College': 'None', 'University': 'None', 'Other': 'None'}
    if age >= 16:
        pool = ['Science', 'Maths', 'Physics', 'Biology', 'Art', 'History ',
                'Psychology', 'Electronics', 'Computing', 'Media studies', 'Sociology']
        count = random(ability // 10)
        rows = []
        for _ in range(count):
            subject = pool.pop(random(len(pool)))
            grade = max(0, min(6, int(e(e(normal(100 - ability, 40) / 15) + 1))))
            rows.append(subject + '      ' + 'ABCDEFG'[grade] + '\n')
        if rows:
            fields['College'] = ''.join(rows)
    if age >= 21 and ability >= 51:
        degree = ['Computing', 'Physics', 'Electrical Engineering', 'Mechanical Engineering',
                  'Software Engineering', 'Systems Engineering', 'Management',
                  'Artificial Intelligence', 'Philosophy', 'Media studies'][random(10)]
        fields['University'] = degree + ', Class ' + str((100 - ability) // 25 + 1)
    if age >= 19 and ability >= 51:
        fields['Other'] = ['Diploma in Computing', 'IEEE Accreditation', 'Certified systems engineer',
                          'Btec in IT', 'Systems Engineering diploma'][random(5)]
    return {'seed': seed, 'age': age, 'after': state, 'fields': fields}


def vectors():
    # Select boundary inputs cheaply, then compute every expected result with
    # exact rationals and explicit stores. This search does not use engine code.
    wanted = {0, 9, 10, 49, 50, 51, 74, 75, 99, 100}
    found, many_subjects = {}, None
    for seed in range(1, 100000):
        state, total = seed, 0.0
        for _ in range(12):
            state ^= state >> 13
            state ^= (state << 21) & 0xffffffff
            state ^= state >> 11
            last = total + ((state * 0xDEADBF03) & 0x7fffffff) / (1 << 31)
            total = struct.unpack('<f', struct.pack('<f', last))[0]
        ability = int(max(0, min(100, 50 + (50 / 3) * (last - 6))))
        if ability in wanted and ability not in found:
            reference = expected(seed, 15)
            assert int(reference['fields']['IQ']) - 50 == ability
            found[ability] = seed
        if ability >= 90 and many_subjects is None:
            candidate = expected(seed, 30)
            if candidate['fields']['College'].count('\n') >= 8:
                many_subjects = candidate
        if wanted == found.keys() and many_subjects:
            break
    assert wanted == found.keys(), found
    result = [expected(seed, age) for seed in found.values()
              for age in [0, 15, 16, 18, 19, 20, 21, 150]]
    result += [expected(seed, 30) for seed in range(1, 97)]
    result += [expected(seed, 21) for seed in [0xffffffff, 0x80000000, 12345]]
    assert many_subjects
    result.append(many_subjects)
    assert {int(v['fields']['IQ']) - 50 for v in result} >= wanted
    assert any(v['fields']['College'].count('\n') >= 8 for v in result)
    assert len({v['fields']['University'].split(',')[0] for v in result if v['fields']['University'] != 'None'}) == 10
    assert len({v['fields']['Other'] for v in result if v['fields']['Other'] != 'None'}) == 5
    assert {row[-1] for v in result if v['fields']['College'] != 'None'
            for row in v['fields']['College'].splitlines()} == set('ABCDEFG')
    return result


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = (base / 'scripts/academic_record.lua').read_text()
    custom = '''local function fields(n,a)
host.field("Name",n);host.field("IQ","Lua-owned IQ");host.field("Other","Qualification "..tostring(a));
host.field("Extra", "Résumé\\r\\n");host.field("Empty", "");host.random(7,7);return nil
end
return {generate=fields,registered=function(n) return fields(n,99) end}'''
    sources = {'custom': custom,
               'minimal': 'return {generate=function(n,a) host.field("Name",n);return nil end,registered=function(n) host.field("Name",n);return nil end}',
               'fresh': 'local count=0;local function f(n) count=count+1;host.field("Name",n);host.field("IQ",tostring(count));return nil end;return {generate=f,registered=f}'}
    bad = {
        'missing': 'return nil',
        'duplicate': 'host.field("Name",n);host.field("Name",n);return nil',
        'other-person': 'host.field("Name","Another person");return nil',
        'value-type': 'host.field("Name",n);host.field("IQ",1);return nil',
        'empty-key': 'host.field("Name",n);host.field("","");return nil',
        'long-key': 'host.field("Name",n);host.field(string.rep("K",128),"");return nil',
        'long-value': 'host.field("Name",n);host.field("Extra",string.rep("X",32769));return nil',
        'nul': 'host.field("Name",n);host.field("Extra",string.char(0));return nil',
        'utf8': 'host.field("Name",n);host.field("Extra",string.char(255));return nil',
        'field-count': 'host.field("Name",n);for i=1,64 do host.field(tostring(i),"") end;return nil',
        'range': 'host.random(1,0);host.field("Name",n);return nil',
        'range-overflow': 'host.random(0,2147483648);host.field("Name",n);return nil',
        'result': 'host.field("Name",n);return true',
        'bank': 'host.bank("443.65.765.2",1);return nil',
        'late-error': 'host.field("Name",n);host.random31();error("academic-private-marker")',
        'budget': 'while true do end',
        'heap': 'local s=string.rep("X",9000000);error(s)',
    }
    for name, body in bad.items():
        sources[name] = 'return {generate=function(n,a) ' + body + ' end,registered=function(n) return nil end}'
    sources['module-host'] = 'host.field("Name","module");' + default
    sources['module-random'] = 'host.random31();' + default
    for name in ['feature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        sources[name] = default
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature': manifest['requires'].append('academic-record-v1')
        if name == 'no-gameplay': manifest['requires'].remove('behaviors-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['records.academic'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['generate']['arguments'] = ['string']
        if name == 'extra-export': declaration['exports']['extra'] = declaration['exports']['registered']
        manifest['behaviors'] = {'academic': declaration}
        manifest['replacements'] = {'org.hackerelite.base:records.academic': 'academic'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite academic ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'vectors.json', vectors())
        result = subprocess.run([str(binary), str(data), str(base), str(root)], cwd=root,
                                capture_output=True, text=True, timeout=120)
        assert 'academic-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
