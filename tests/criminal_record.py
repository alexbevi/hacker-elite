# SPDX-License-Identifier: GPL-3.0-or-later
"""Criminal fields and conditional RNG against an independent numeric model."""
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
from gameplay_pack_fixture import behavior_script, gameplay_pack

ORDINARY = {0: 'Murder', 1: 'Armed Robbery', 2: 'Robbery', 3: 'Petty theft',
    8: 'Disturbing the peace', 9: 'Reckless driving', 10: 'Man-slaughter', 11: 'G-B-H', 12: 'Rape'}
AGENT = {0: 'High tech fraud', 1: 'Willful destruction of data', 2: 'Theft of sensitive data',
    3: 'Unlawful access of classified data', 8: 'Falsifying academic results',
    9: 'Illegal modification of credit rating', 10: 'Illegally transfering funds',
    11: 'Credit card fraud', 12: 'Destruction of financial data'}


def reference(seed, age, rating, exact=True):
    state = seed

    def draw(count):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0xffffffff) % count

    def scaled(bound):
        return (draw(1 << 31) * bound) >> 31

    def normal():
        total = F(0) if exact else 0.0
        for _ in range(12):
            bits = draw(1 << 31)
            last = total + (F(bits, 1 << 31) if exact else bits / (1 << 31))
            if exact:
                last = rounded(last, 64)
                total = rounded(last, 24, -126)
            else:
                total = struct.unpack('<f', struct.pack('<f', last))[0]
        return int(max(0, min(12, 2 * (last - 6) + 6)))

    gate, count, ids = scaled(100), None, []
    if gate < (20 if rating == 0 else 40):
        count = scaled(4) + age // 10 if rating == 0 else rating + scaled(2)
        if count >= 1 << 31:
            count -= 1 << 32
        assert count <= 20, 'Unbounded default input belongs to the budget check'
        ids = [normal() for _ in range(count)]
    pool = ORDINARY if rating == 0 else AGENT
    rows = ''.join(pool[i]+'\n' for i in ids if i in pool)
    return {'seed': seed, 'age': age, 'rating': rating, 'after': state,
        'fields': {'Name': "Zoë O'Connor", 'Convictions': rows or 'None'},
        'gate': gate, 'count': count, 'ids': ids}


def vectors():
    inputs = {(s, [0, 9, 10, 21, 150][s % 5], r) for s in range(1, 97) for r in [0, 16]}
    wanted = {(r, i) for r in [0, 16] for i in range(13)}
    gates, overflow, budget = set(), None, None
    for seed in range(1, 40000):
        for rating in [0, 16]:
            v = reference(seed, 150, rating, False)
            found = {(rating, i) for i in v['ids']} & wanted
            if found:
                inputs.add((seed, 150, rating));wanted -= found
            if v['gate'] in [0, 19, 20, 39, 40, 99] and (rating, v['gate']) not in gates:
                gates.add((rating, v['gate']))
                inputs.update((seed, age, rating) for age in [0, 150])
            if rating == 16 and v['gate'] < 40:
                # The same second draw controls signed overflow at INT32_MAX.
                if v['count'] == 17 and overflow is None: overflow = seed
                if v['count'] == 16 and budget is None: budget = seed
        if not wanted and len(gates) == 12 and overflow and budget:
            break
    assert not wanted and len(gates) == 12 and overflow and budget
    inputs.add((overflow, 21, 0x7fffffff))
    inputs.update((s, 150, r) for s in [0xffffffff, 0x80000000, 12345] for r in [0, 1, 16])
    result = [reference(*values) for values in sorted(inputs)]
    assert any(v['gate'] < 20 and v['count'] == 0 for v in result)
    assert any(v['count'] and v['count'] > 0 and v['fields']['Convictions'] == 'None' for v in result)
    assert {(v['rating'], i) for v in result for i in v['ids'] if v['rating'] in [0, 16]} >= {
        (r, i) for r in [0, 16] for i in range(13)}
    return result, budget


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    original = behavior_script(base, 'records.criminal').read_text()
    sources = {
        'custom': '''local function f(n,a,r)
host.field("Name",n);host.field("Convictions","Lua "..tostring(a).."/"..tostring(r));
host.field("Extra","Résumé\\r\\n");host.random(7,7);return nil end
return {generate=f,registered=function(n)return f(n,99,7)end}''',
        'lists': original.replace('"Murder"', '"Lua civil é"').replace('"High tech fraud"', '"Lua agent é"'),
        'minimal': 'local function f(n)host.field("Name",n);return nil end;return {generate=f,registered=f}',
        'fresh': 'local c=0;local function f(n)c=c+1;host.field("Name",n);host.field("Count",tostring(c));return nil end;return {generate=f,registered=f}',
        'module-host': 'host.field("Name","module")\n'+original,
        'module-random': 'host.random31()\n'+original,
        'late-error': 'local function f(n)host.field("Name",n);host.random(1,2);error("criminal-private-marker")end;return {generate=f,registered=f}',
    }
    for name in ['feature', 'schema', 'signature', 'registered-signature', 'extra-export', 'no-gameplay']:
        sources[name] = original
    for name, source in sources.items():
        folder = root/name;manifest = gameplay_pack(folder)
        if name != 'feature':manifest['requires'].append('criminal-record-v1')
        if name == 'no-gameplay':manifest['requires'].remove('behaviors-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['records.criminal'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema':declaration['state_schema'] = 1
        if name == 'signature':declaration['exports']['generate']['arguments'] = ['string', 'integer']
        if name == 'registered-signature':declaration['exports']['registered']['arguments'].append('integer')
        if name == 'extra-export':declaration['exports']['extra'] = declaration['exports']['registered']
        manifest['behaviors'] = {'criminal': declaration}
        manifest['replacements'] = {'org.hackerelite.base:records.criminal': 'criminal'}
        write_json(folder/'manifest.json', manifest)
        (folder/'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite criminal fields ') as directory:
        root = Path(directory);fixtures(root, base)
        rows, budget = vectors()
        write_json(root/'vectors.json', rows);write_json(root/'budget.json', budget)
        result = subprocess.run([str(binary), str(data), str(base), str(root)],
            cwd=root, capture_output=True, text=True, timeout=120)
        print(result.stdout, end='')
        assert 'criminal-private-marker' not in result.stdout+result.stderr
        assert result.returncode == 0, result.stderr
