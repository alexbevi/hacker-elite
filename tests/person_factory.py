# SPDX-License-Identifier: GPL-3.0-or-later
"""Dynamic births against independent name, device, record and financial vectors."""
import copy
from fractions import Fraction as F
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from academic_record import expected as academic
from social_security_record import expected as social
from criminal_record import reference as criminal
from extended_float import rounded
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack


def reference(seed, agent, indexed=False, fallback=False, history=False):
    state = seed
    first = ['Ada', 'Robin']
    last = [f'Surname{i}' for i in range(160)]
    aliases = [f'Alias{i}' for i in range(80)]
    occupied, devices = [(12, 13)], []
    e = lambda value: rounded(F(value), 64)
    f32 = lambda value: rounded(F(value), 24, -126)

    def draw(count):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0xffffffff) % count

    def normal(mean, variation):
        total = F(0)
        for _ in range(12):
            value = e(total + F(draw(1 << 31), 1 << 31))
            total = f32(value)
        value = e(e(e(F(variation) / 3) * e(value - 6)) + mean)
        return max(F(mean - variation), min(F(mean + variation), value))

    def name():
        return first[draw(len(first))] + ' ' + last.pop(draw(len(last)))

    def position():
        for _ in range(33):
            x, y = draw(593), draw(314)
            if all(abs(x - a) > 1 or abs(y - b) > 1 for a, b in occupied): break
        return x, y

    if agent: name()
    human = name()
    handle = rank = None
    if agent:
        aliases.pop(draw(len(aliases)))
        handle = aliases.pop(draw(len(aliases)))
    x, y = position()
    home = '.'.join(reversed([str(draw(1000)) for _ in range(4)]))
    occupied.append((x, y))
    devices.append([home, human + "'s Personal Computer", human, x, y, 16, 0, 1, 0])
    x, y = position()
    digits = ''.join(str(draw(10)) for _ in range(10))[::-1]
    phone = '(0' + digits[:4] + ')' + digits[4:]
    occupied.append((x, y))
    devices.append([phone, human + "'s Voice Phone System", human, x, y, 32, 0, 1, 0])
    age, photo, voice = int(normal(30, 10 if agent else 20)), draw(21), draw(4) + 1
    if agent: rank = int(normal(7, 7))
    records = []
    for rule in [lambda: social(state, age), lambda: criminal(state, age, rank or 0), lambda: academic(state, age)]:
        result = rule(); state = result['after']; fields = result['fields']; fields['Name'] = human
        records.append(fields)
    # The last three banks insert as Middle, Zulu, Alpha in the same subtree.
    banks = ['10.20.30.41', 'bank-Middle', 'bank-Alpha', 'bank-Zulu'] if indexed else ['10.20.30.41']
    def create_bank():
        # The person company occupies the other position in the company-name tree.
        while draw(2) != 0:
            pass
        occupied.append(position())
        address = '.'.join(reversed([str(draw(1000)) for _ in range(4)]))
        cursor = draw(999999)
        draw(3)  # Discarded word.
        draw(3)  # Password word.
        for _ in range(draw(5)):
            draw(8)
            draw(26)
        return address, cursor

    if fallback:
        bank, previous = create_bank()
    else:
        bank = banks[draw(len(banks))]
        previous = 6 if bank == '10.20.30.41' else 21
    credit, factor = int(normal(10, 10)), f32(normal(1000, 500))
    loan = 0
    if credit < 10:
        raw = int(e(normal(10 - credit, 5) * 1000))
        loan = max(0, (abs(raw) // 100) * (-1 if raw < 0 else 1) * 100)
    draw(3)
    # The fixture inserts 50, 3, then 6, updating its captured allocation cursor.
    occupied_accounts = [50, 3, 6] if bank == '10.20.30.41' else []
    number = previous
    while True:
        number = ((number + draw(999999) + 0x80000000) & 0xffffffff) - 0x80000000
        if number not in occupied_accounts: break
    balance = ((int(e((credit - 6) * factor)) + loan + 0x80000000) & 0xffffffff) - 0x80000000
    if history:
        # Each iteration starts one second before the cutoff. The first same-name
        # bank is offline, so the counterparty is a new bank with no accounts.
        assert fallback and balance > 0
        while True:
            create_bank()
            days, hours, minutes = draw(14), draw(24), draw(60)
            if days or hours or minutes:
                break
    return dict(after=state, name=human, age=age, photo=photo, voice=voice, handle=handle, rank=rank,
                devices=devices, records=records, finance=[bank, credit, number, balance, loan],
                pools=['\n'.join(first), '\n'.join(last), '\n'.join(aliases)])


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    custom = '''return {create=function(kind)
host.world()
local id=host.person('Lua '..kind..'10',88,'10.20.30.40','10.20.30.41','10.20.30.40',7,8,true)
if kind=='agent' then host.agent(id,'LuaAgent',42) end
host.person_status(id,-7)
host.capture_naming_pools('Lua','','')
host.random(7,7)
return id end}'''
    director = custom.replace('host.world()', "host.world();host.company('Lua firm','','',0,0,0,0,false);host.company_managing_director('Lua firm','Lua director')")
    variants = {
        'custom': custom,
        'director': director,
        'double-director': director.replace("host.company_managing_director('Lua firm','Lua director')", "host.company_managing_director('Lua firm','Lua director');host.company_managing_director('Lua firm','second')"),
        'module-error': 'error("factory-private-marker")',
        'module-host': 'host.world();' + custom,
        'missing-world': custom.replace('host.world()', ''),
        'double-world': custom.replace('host.world()', 'host.world();host.world()'),
        'wrong-id': custom.replace('return id', 'return id+1'),
        'wrong-kind': custom.replace("if kind=='agent'", 'if true'),
        'double-person': custom.replace('host.person_status', "host.person('Second',33,'10.20.30.40','10.20.30.40','10.20.30.40',1,1,true);host.person_status"),
        'foreign-person': custom.replace('host.person_status(id,-7)', 'host.person_status(7,-7)'),
        'missing-status': custom.replace('host.person_status(id,-7)', ''),
        'double-status': custom.replace('host.person_status(id,-7)', 'host.person_status(id,-7);host.person_status(id,0)'),
        'missing-pools': custom.replace("host.capture_naming_pools('Lua','','')", ''),
        'double-pools': custom.replace("host.capture_naming_pools('Lua','','')", "host.capture_naming_pools('Lua','','');host.capture_naming_pools('','','')"),
        'foreign-director': custom.replace('host.world()', "host.world();host.company_managing_director('Fixture Company','other')"),
        'foreign-admin': custom.replace('host.world()', "host.world();host.company_administrator('Fixture Company','other')"),
        'old-account': custom.replace('host.world()', "host.world();host.account('10.20.30.41','new','x',1)"),
        'academic-role': custom.replace('host.world()', "host.world();host.academic('academic')"),
        'registered': custom.replace('host.world()', 'host.world();host.registered_record()'),
        'late-error': custom.replace('return id', 'error("factory-private-marker")'),
        'budget': custom.replace('return id', 'while true do end'),
        'cancel': custom.replace('return id', 'host.resource("data/cancel.txt");return id'),
    }
    for name in ['feature', 'signature', 'schema']: variants[name] = custom
    for name, source in variants.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('person-factory-v1')
        declaration = copy.deepcopy(model['behaviors']['world.person-factory']); declaration['script'] = 'scripts/flow.lua'
        if name == 'signature': declaration['exports']['create']['result'] = 'nil'
        if name == 'schema': declaration['state_schema'] = 1
        manifest['behaviors'] = {'factory': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.person-factory': 'factory'}
        if name == 'custom':
            manifest['requires'].append('actor-ratings-v1')
            ratings = copy.deepcopy(model['behaviors']['world.actor-ratings'])
            ratings['exports'].pop('preserve_history', None)
            ratings['script'] = 'scripts/ratings.lua'
            ratings['exports']['create']['function'] = 'create'
            ratings['exports']['prepare']['function'] = 'prepare'
            manifest['behaviors']['ratings'] = ratings
            manifest['replacements']['org.hackerelite.base:world.actor-ratings'] = 'ratings'
            (folder / 'scripts/ratings.lua').write_text('''return {
              create=function(kind,rank)
                host.set("uplink",kind=="agent" and rank or 0)
                host.set("uplink_score",kind=="agent" and 777 or 0)
                host.set("neuromancer",0);host.set("neuromancer_score",0)
                host.set("credit",kind=="agent" and rank or 0)
                return nil
              end,
              prepare=function(kind)return nil end
            }''')
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)
    for name, body in {
        'nested-error': 'error("factory-private-marker")',
        'nested-custom': '''host.world();assert(not i and not host.financial_index_host)
host.financial_account('10.20.30.41',id,id+100,'selected-secret',3,42,0)
host.financial_person(id,99,0);host.random(7,7);return nil''',
    }.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}; manifest['requires'].append('financial-record-v1')
        declaration = copy.deepcopy(model['behaviors']['records.financial']); declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'record': declaration}; manifest['replacements'] = {'org.hackerelite.base:records.financial': 'record'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text('return {generate=function(n,id,i) ' + body + ' end}')

    folder = root / 'bank-error'; manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    manifest['requires'].append('public-bank-v1')
    declaration = copy.deepcopy(model['behaviors']['world.public-bank']); declaration['script'] = 'scripts/bank.lua'
    manifest['behaviors'] = {'bank': declaration}; manifest['replacements'] = {'org.hackerelite.base:world.public-bank': 'bank'}
    write_json(folder / 'manifest.json', manifest)
    (folder / declaration['script']).write_text('return {public_bank=function() error("factory-private-marker") end}')

    for name,command in {'rating-error':'host.set("credit",3);error("factory-private-marker")',
                         'rating-budget':'while true do end',
                         'rating-calls':'for i=1,1000 do host.known("credit") end'}.items():
        folder=root/name;manifest=gameplay_pack(folder)
        manifest['dependencies']={'org.hackerelite.base':model['version']};manifest['requires'].append('actor-ratings-v1')
        ratings=copy.deepcopy(model['behaviors']['world.actor-ratings']);ratings['script']='scripts/flow.lua'
        ratings['exports'].pop('preserve_history', None)
        ratings['exports']['create']['function']='create';ratings['exports']['prepare']['function']='prepare'
        manifest['behaviors']={'ratings':ratings};manifest['replacements']={'org.hackerelite.base:world.actor-ratings':'ratings'}
        write_json(folder/'manifest.json',manifest)
        (folder/'scripts/flow.lua').write_text('return {create=function(k,r) '+command+' end,prepare=function(k)return nil end}')


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite person factory ') as directory:
        root = Path(directory); fixtures(root, base)
        vectors = [dict(seed=seed, agent=agent) for seed in [1, 3, 12345, 0x80000000, 0xffffffff] for agent in [False, True]]
        indexed = [dict(v, indexed=True) for v in vectors]
        indexed += [dict(seed=2, agent=agent, indexed=True) for agent in [False, True]]
        assert {reference(**v)['finance'][0] for v in indexed} >= {'bank-Alpha', 'bank-Zulu'}
        vectors += indexed
        vectors += [dict(seed=1, agent=agent, fallback=True) for agent in [False, True]]
        vectors.append(dict(seed=1, agent=False, fallback=True, history=True))
        write_json(root / 'vectors.json', vectors)
        for suffix in [[], ['restart']]:
            before = {str(p): (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'saved').rglob('*') if p.is_file()}
            result = subprocess.run([str(binary), str(data), str(base), str(root), *suffix], capture_output=True, text=True, timeout=150)
            assert 'factory-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='', flush=True); assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {str(p): (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'saved').rglob('*') if p.is_file()}, 'Restore wrote saves'
            else:
                actual = json.loads((root / 'actual.json').read_text()); expected = [reference(**v) for v in vectors]
                for v, got, want in zip(vectors, actual, expected):
                    for key in want:
                        assert got[key] == want[key], f'{v}: {key}\nactual={got[key]}\nexpected={want[key]}'
                assert len(actual) == len(vectors)
                print(f'{len(vectors)} ordinary/agent creation, record-order and RNG vectors matched', flush=True)
