# SPDX-License-Identifier: GPL-3.0-or-later
"""Financial preparation against independent rational arithmetic and pointer trees."""
import copy
from fractions import Fraction as F
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from extended_float import rounded
from fixtures.central_mainframe import expected as expected_mainframe
from gameplay_pack_fixture import behavior_script, gameplay_pack
from lan_factory import expected as expected_lan
from mission_generation import Random

A = 'Alpha Beta Gamma Delta Epsilon Zeta Eta Theta Iota Kappa Lambda Mu Nu Xi Omicron Pi'.split()
B = ['Net', 'Systems', 'Labs']
WORDS = ['alpha', 'bravo', 'charlie']


def reference(seed, initial, current, extra=False):
    random = Random(seed)
    e = lambda value: rounded(F(value), 64)
    f32 = lambda value: rounded(F(value), 24, -126)

    def draw(count):
        return random.draw(0, count - 1)

    def normal(mean, variation):
        mean, variation, total = F(mean), F(variation), F(0)
        for _ in range(12):
            last = e(total + F(draw(0x80000000), 1 << 31))
            total = f32(last)
        value = e(e(e(variation / 3) * e(last - 6)) + mean)
        low, high = e(mean - variation), e(mean + variation)
        if value < low: value = low
        if value > high: value = high
        return value

    hosts = [dict(address=address, x=12, y=13) for address in current['hosts']]
    companies, computers = [], []
    a, used = A[:], {'Fixture Company'}

    def name():
        nonlocal a
        options = [(i, [bv for bv in B if av + ' ' + bv not in used]) for i, av in enumerate(a)]
        options = [(i, endings) for i, endings in options if endings]
        if not options:
            a = A[:]
            return name()
        i, endings = options[random.scaled(len(options))]
        result = a.pop(i) + ' ' + endings[random.scaled(len(endings))]
        return result

    def location():
        for _ in range(33):
            x, y = random.scaled(593), random.scaled(314)
            if not any(abs(x - host['x']) <= 1 and abs(y - host['y']) <= 1 for host in hosts): break
        d, c, b, av = [random.scaled(1000) for _ in range(4)]
        address = f'{av}.{b}.{c}.{d}'
        hosts.append(dict(address=address, x=x, y=y))
        return address, x, y

    def password(): return random.password_word(WORDS)

    def complex_password():
        password()
        password()
        for _ in range(random.scaled(5)):
            random.scaled(8)
            random.scaled(26)

    banks = [[current['bank'], None, [[current['number'], 'current']]]]
    for _ in range(7):
        name()
        company = name(); used.add(company)
        size = int(f32(normal(4, 4)))
        growth = int(f32(normal(10, 20)))
        alignment = int(normal(0, 50))
        public, x, y = location()
        speed = int(normal(-1, F(float.fromhex('-0x1.99999ap-4'))))
        computers.append([public, company + ' Public Access Server', company, x, y, 1, speed, 0, 0, [], None, []])
        internal, x, y = location()
        speed, difficulty = int(normal(15, F(1.5))), int(normal(45, F(6.75)))
        systems = [[kind, max(1, min(5, (size - threshold) // 3)), True, False]
                   for threshold, kind in [(1, 4), (8, 1), (10, 2)] if size > threshold]
        capacity, secret = int(normal(100, 40)), password()
        computers.append([internal, company + ' Internal Services Machine', company, x, y, 2, speed,
                          3 if size < 5 else 5 if size < 12 else 9, difficulty, systems, capacity,
                          [[1, {'Name': 'admin', 'Password': secret, 'Security': '1'}]]])
        frame = expected_mainframe(dict(seed=random.state, size=size, company=company, words=WORDS), dict(hosts=hosts))
        hosts.append({key: frame[key] for key in ('address', 'x', 'y')})
        random.state = frame['seed']
        computers.append([frame['address'], company + ' Central Mainframe', company, frame['x'], frame['y'],
                          4, frame['speed'], 9, frame['difficulty'],
                          [[kind, level, True, False] for kind, level in frame['systems']], frame['capacity'],
                          [[1, {'Name': 'admin', 'Password': frame['password'], 'Security': '1'}]]])
        lan = expected_lan(dict(size=size, words=WORDS), dict(random_state=random.state, hosts=hosts))
        hosts.append({key: lan[key] for key in ('address', 'x', 'y')})
        hosts.extend(lan['aliases'])
        random.state = lan['seed']
        computers.append([lan['address'], company + ' Local Area Network', company, lan['x'], lan['y'],
                          64, 5, 9, 0, [[1, 5, True, False], [4, 5, True, False]], lan['capacity'],
                          [[1, {'Name': 'admin', 'Password': lan['admin'], 'Security': '1'}]]])
        month = current['date'] // 2592000 % 12
        prices = [0] * 12
        prices[month] = max(1, int(e(e(e(normal(0, 30) + 100) / 100) * size)))
        for offset in range(1, 12):
            draw31 = draw(1 << 31)
            prices[(month - offset) % 12] = (size * draw31) // (1 << 31) if size else -1
        address, x, y = location()
        banks.append([address, random.scaled(999999), []])
        computers.append([address, company + ' International Bank', company, x, y, 8, 5, 9, 100,
                          [[1, 5, True, False], [4, 5, True, False]], None, []])
        complex_password()
        companies.append([company, 'internal@' + company + '.net', public, 3, size, growth, alignment, False,
                          month, prices])

    # An independent pointer tree retains lexical decimal-key preorder. The
    # production owner stores the same order in a flat validated representation.
    roots, records = {}, {}

    def insert(root, account):
        if root is None: return [account, None, None]
        side = 1 if str(account[0]) < str(root[0][0]) else 2
        root[side] = insert(root[side], account)
        return root

    def visit(root):
        return [] if root is None else [root[0], *visit(root[1]), *visit(root[2])]

    def signed(value): return ((value + 0x80000000) & 0xffffffff) - 0x80000000
    def quotient(value, divisor): return -(abs(value) // divisor) if value < 0 else value // divisor
    def date(month, day): return (((2010 - 1970) * 12 + month - 1) * 30 + day - 1) * 86400
    people = []
    cohort = [(7, 'Saved owner é'), (9, 'Other owner')] + ([(10, 'New owner é')] if extra else [])
    for person, owner in cohort:
        bank = banks[1 + random.scaled(7)]
        credit = int(normal(10, 10))
        factor = f32(normal(1000, 500))
        loan = 0 if credit >= 10 else max(0, quotient(int(e(normal(10 - credit, 5) * 1000)), 100) * 100)
        secret = password()
        number = bank[1]
        while True:
            number = signed(number + random.scaled(999999))
            if number not in {account[0] for account in bank[2]}: break
        balance = signed(int(e((credit - 6) * factor)) + loan)
        account = [number, person, balance, loan, []]
        bank[1] = number
        roots[bank[0]] = insert(roots.get(bank[0]), account)
        bank[2] = visit(roots[bank[0]])
        entries = records.setdefault(bank[0], [])
        entries.append([len(entries) + 1, {'Name': str(number), 'Password': secret, 'Security': '3', 'Account Number': str(number)}])
        entries.sort(key=lambda entry: entry[1]['Name'])
        people.append([person, credit, 0, [[bank[0], number]]])
        if balance > 0:
            cursor = date(2, 24) if initial else date(4, 1)
            while cursor < date(3, 24):
                receiver = banks[1 + random.scaled(7)]
                if receiver[2]:
                    target = receiver[2][random.scaled(len(receiver[2]))]
                    if receiver[0] != bank[0] or target[0] != number:
                        mean = f32(e(balance * F(float.fromhex('0x1.333334p-2'))))
                        variation = f32(e(balance * F(float.fromhex('0x1.99999ap-3'))))
                        amount = quotient(int(normal(mean, variation)), 50) * 50
                        if amount > 0:
                            account[4].append([cursor, bank[0], owner, 6, 0, [f'{receiver[0]} {target[0]}', str(amount), owner]])
                            target[4].append([cursor, bank[0], owner, 7, 0, [f'{bank[0]} {number}', str(amount), owner]])
                cursor += random.scaled(14) * 86400 + random.scaled(24) * 3600 + random.scaled(60) * 60
    for computer in computers:
        if computer[5] == 8: computer[-1] = records.get(computer[0], [])
    return {'after': random.state, 'banks': banks, 'people': people, 'computers': computers, 'companies': companies}


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = behavior_script(base, 'world.financial').read_text()
    custom = '''local function f(n,initial)
host.world();host.reference_current()
local t="org.hackerelite.base:world.population.identity"
host.company("Lua Finance","","lua-bank",3,2,-1,7,false)
host.computer("lua-bank","Lua Bank","Lua Finance",t,t,20,30,true,1,true,8,5,9,100,true,true)
host.financial_bank("lua-bank",999)
host.financial_account("lua-bank",7,50,"lua-secret-a",3,-200,3000)
host.financial_account("lua-bank",9,3,"lua-secret-b",3,100,-7)
host.financial_account("lua-bank",7,6,"lua-secret-c",3,200,0)
host.financial_person(7,-4,1);host.financial_person(9,20,0)
host.financial_log("lua-bank",50,host.date(2010,2,24,0,0,0),"1.2.3.4","Lua actor",6,0,"Lua counterpart","500","Lua actor")
assert(host.financial_number("lua-bank",1)==3 and host.financial_owner("lua-bank",50)=="Saved owner é")
host.random(7,7);return nil end
return {initialize=f}'''
    variants = {
        'custom': custom,
        'empty': 'return {initialize=function(n,i) host.world();return nil end}',
        'paths': default.replace('data/companya.txt', 'data/lua-a.txt').replace('data/companyb.txt', 'data/lua-b.txt').replace('data/wordlist.txt', 'data/lua-words.txt'),
        'module-error': 'error("financial-private-marker")',
        'module-host': 'host.current_bank();' + custom,
        'missing-world': custom.replace('host.world();', ''),
        'double-world': custom.replace('host.world();', 'host.world();host.world();'),
        'old-bank': custom.replace('host.financial_bank("lua-bank",999)', 'host.financial_bank("10.20.30.41",999)'),
        'wrong-type': custom.replace('true,8,5,9,100', 'true,2,5,9,100'),
        'unknown-person': custom.replace('"lua-bank",7,50', '"lua-bank",999,50'),
        'duplicate-account': custom.replace('"lua-bank",7,6', '"lua-bank",7,50'),
        'missing-terms': custom.replace('host.financial_person(7,-4,1);', ''),
        'duplicate-terms': custom.replace('host.financial_person(7,-4,1);', 'host.financial_person(7,-4,1);host.financial_person(7,0,0);'),
        'bad-selection': custom.replace('host.financial_person(7,-4,1)', 'host.financial_person(7,-4,2)'),
        'overflow-credit': custom.replace('host.financial_person(7,-4,1)', 'host.financial_person(7,2147483648,1)'),
        'current-account': custom.replace('host.financial_bank("lua-bank",999)', 'host.financial_account(host.current_bank(),7,10,"secret",3,0,0)'),
        'current-log': custom.replace('host.financial_log("lua-bank",50', 'host.financial_log(host.current_bank(),1'),
        'unknown-date': custom.replace('host.date(2010,2,24,0,0,0)', 'host.date(2010,2,31,0,0,0)'),
        'bad-key': custom.replace('host.world();', 'host.world();host.resource("data/../bad");'),
        'late-error': custom.replace('host.random(7,7);return nil', 'host.random(7,7);error("financial-private-marker")'),
        'old-company-factory': custom.replace('host.reference_current()', 'host.reference_current();host.create_mainframe("Fixture Company")'),
        'budget': 'return {initialize=function(n,i) host.world();while true do end end}',
        'names-exhausted': default.replace('tokens(a_path, true)', '{"Only"}').replace('tokens(b_path, true)', '{"Bank"}'),
    }
    record = '''local function generate(n,id,initial)
host.world()
local bank=host.financial_host(1)
host.financial_account(bank,id,id+3,"record-private-secret",3,-200,3000)
host.financial_person(id,47,0);host.random(7,7);return nil end
return {initialize=function(n,i)host.world();return nil end,generate=generate}'''
    records = {
        'record-custom': record,
        'record-module': 'host.world();' + record,
        'record-missing-world': record.replace('host.world()', ''),
        'record-double-world': record.replace('host.world()', 'host.world();host.world()'),
        'record-wrong-person': record.replace('bank,id,id+3', 'bank,7,id+3'),
        'record-no-terms': record.replace('host.financial_person(id,47,0);', ''),
        'record-double-terms': record.replace('host.financial_person(id,47,0);', 'host.financial_person(id,47,0);host.financial_person(id,1,0);'),
        'record-new-company': record.replace('host.world()', 'host.world();host.company("bad","","",0,0,0,0,false)'),
        'record-new-bank': record.replace('host.world()', 'host.world();host.financial_bank("bad",0)'),
        'record-current': record.replace('host.world()', 'host.world();host.reference_current()'),
        'record-recursive': record.replace('host.world()', 'host.world();host.financial_record(id,initial)'),
        'record-current-log': record.replace('host.world()', 'host.world();host.financial_log(host.current_bank(),host.financial_number(host.current_bank(),0),host.world_date(),"x","x",6,0,"x","x","x")'),
        'record-late-error': record.replace('host.random(7,7);return nil', 'host.random(7,7);error("financial-private-marker")'),
        'record-budget': record.replace('host.random(7,7);return nil', 'while true do end'),
        'record-source': record.replace('host.world()', 'host.world();host.resource("data/wordlist.txt")'),
        'record-signature': record,
    }
    variants.update(records)
    for name in ['feature', 'signature', 'schema', 'missing-export']: variants[name] = custom
    for name, source in variants.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        v2 = name in ['paths', 'names-exhausted']
        if name != 'feature': manifest['requires'].append('financial-record-v1' if name in records else 'financial-world-v2' if v2 else 'financial-world-v1')
        manifest['requires'].append('computer-revelation-v1')
        if name in ['paths', 'names-exhausted', 'old-company-factory']:
            manifest['requires'] += ['company-mainframe-creation-v1', 'company-lan-creation-v1']
        if 'host.initialize_stock(company)' in source:
            manifest['requires'].append('company-stock-v1')
        target = 'records.financial' if name in records else 'world.financial'
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'signature': declaration['exports']['initialize']['arguments'] = ['string']
        if name == 'record-signature': declaration['exports']['generate']['arguments'] = ['string', 'integer']
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'missing-export': declaration['exports']['other'] = declaration['exports'].pop('initialize')
        manifest['behaviors'] = {'financial': declaration}
        manifest['replacements'] = {'org.hackerelite.base:' + target: 'financial'}
        if name == 'paths':
            records_declaration = copy.deepcopy(model['behaviors']['records.financial'])
            records_declaration['script'] = 'scripts/flow.lua'
            manifest['requires'].append('financial-record-v1')
            manifest['behaviors']['records'] = records_declaration
            manifest['replacements']['org.hackerelite.base:records.financial'] = 'records'
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)

    folder = root / 'bank-mainframe'
    manifest = gameplay_pack(folder)
    manifest['requires'].append('central-mainframe-v1')
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    declaration = copy.deepcopy(model['behaviors']['world.central-mainframe'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'factory': declaration}
    manifest['replacements'] = {'org.hackerelite.base:world.central-mainframe': 'factory'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/flow.lua').write_text('''return {central_mainframe=function(company)
local address = "bank-frame-" .. host.location_count()
host.computer(address, company .. " Fixture Mainframe", company, "org.hackerelite.base:world.computer.mainframe",
    "org.hackerelite.base:world.company.name", 10, 20, false, 1, true, 4, 5, 9, 0, true, false)
host.bank(address, 10)
host.challenges(address)
host.challenge(address, "voice", 7)
return address end}''')


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite financial world ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        vectors = [{'seed': seed, 'initial': initial} for seed in [1, 12345, 0xffffffff] for initial in [False, True]]
        vectors.append({'seed': 3, 'initial': True})
        write_json(root / 'vectors.json', vectors)
        command = [str(binary), str(data), str(base), str(root)]
        for suffix in [[], ['restart']]:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                      for p in (root / 'saved').rglob('*') if p.is_file()}
            result = subprocess.run([*command, *suffix], capture_output=True, text=True, timeout=150)
            assert 'financial-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='', flush=True)
            assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                                  for p in (root / 'saved').rglob('*') if p.is_file()}, 'Financial restore wrote profile files'
            else:
                baseline = json.loads((root / 'baseline.json').read_text())
                expected = [reference(v['seed'], v['initial'], baseline) for v in vectors]
                actual = json.loads((root / 'actual.json').read_text())
                assert len(actual) == len(expected) == len(vectors)
                for v, got, wanted in zip(vectors, actual, expected):
                    assert got == wanted, f'Independent financial vector differs: {v}\nactual={got}\nexpected={wanted}'
                record_expected = [reference(v['seed'], v['initial'], baseline, True) for v in vectors]
                record_actual = json.loads((root / 'records.json').read_text())
                assert len(record_actual) == len(record_expected) == len(vectors)
                for v, got, wanted in zip(vectors, record_actual, record_expected):
                    assert got == wanted, f'Independent appended-person financial vector differs: {v}\nactual={got}\nexpected={wanted}'
                assert any(account[4] for v in expected for b in v['banks'][1:] for account in b[2]), 'No seeded history covered'
                print(f'{len(vectors)} initialization and appended-person financial/RNG vectors matched', flush=True)
