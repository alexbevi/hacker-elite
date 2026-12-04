# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected criminal startup, independent password/record ordering and restart."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from criminal_record import reference as criminal
from fixtures.internal_services import ConstructorRandom
from gameplay_pack_fixture import gameplay_pack

PEOPLE = [('Zed Human', 0, 8), ('Ada Human', 21, 16), ('Zoë Human', 150, 1)]


def reference(seed, collide=False, short=False):
    random = ConstructorRandom(seed)
    pool = [b'a', b'bravo', b'charlie'] if short else [b'alpha', b'bravo', b'charlie']

    def draw(count):
        return random.draw(0, count - 1)

    first = random.scaled(593), random.scaled(314)
    occupied = first if collide else (2, 2)
    x, y = first
    for attempt in range(33):
        if attempt:
            x, y = random.scaled(593), random.scaled(314)
        if abs(x - occupied[0]) > 1 or abs(y - occupied[1]) > 1:
            break

    def password(complex):
        if not complex:
            return random.password_word(pool).decode()
        assert len(random.password_word(pool)) <= 8
        word = random.password_word(pool)
        buffer = bytearray(word[:8].ljust(8, b'\0'))
        for _ in range(draw(5)):
            index = draw(8)
            buffer[index] = ord('a') + draw(26)
        return buffer.split(b'\0', 1)[0].decode()

    records = [{'id': i + 1, 'fields': {'Name': name, 'Password': password(i < 2), 'Security': str(level)}}
               for i, (name, level) in enumerate([('admin', 1), ('readwrite', 2), ('readonly', 4)])]
    for i, (name, age, rating) in enumerate(PEOPLE):
        result = criminal(random.state, age, rating)
        random.state = result['after']
        fields = result['fields']; fields['Name'] = name
        entry = {'id': i + 4, 'fields': fields}
        index = next((j for j, r in enumerate(records) if r['fields']['Name'] > name), len(records))
        records.insert(index, entry)
    player = {'id': 7, 'fields': {'Name': 'Agent', 'Convictions': 'None'}}
    index = next((i for i, r in enumerate(records) if r['fields']['Name'] > 'Agent'), len(records))
    records.insert(index, player)
    return {'seed': seed, 'occupied': occupied, 'x': x, 'y': y, 'after': random.state, 'short': short, 'records': records}


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = (base / 'scripts/criminal_world.lua').read_text()
    custom = '''local text="org.hackerelite.base:world.population.identity"
local function f(n)
host.world();host.company("Lua Justice Owner","","",0,0,0,0,false)
host.computer("lua-criminal","Lua Justice Store","Lua Justice Owner",text,text,20,30,true,1,false,0,9,0,17,true,true)
host.system("lua-criminal",1,2,false);host.account("lua-criminal","admin","custom-private-password",1)
host.account_field("lua-criminal","admin","Tag","same");host.cypher("lua-criminal",23)
host.criminal("lua-criminal")
for i=host.person_count()-1,0,-1 do local id=host.person_id(i)
 if host.person_age(id)>=21 and host.person_rating(id)>=1 and host.person_name(id)~="" then
  host.criminal_record(id,"Tag")
 end
end
local player=host.criminal_registered_record("Name")
host.record_field("lua-criminal",player,"Extra","custom field")
return nil end
return {initialize=f}'''
    sources = {
        'custom': custom,
        'preserve': custom.replace('host.record_field("lua-criminal",player,"Extra","custom field")', 'host.record_field("lua-criminal",player,"Extra","custom field");if host.legacy_convictions_known() then host.record_field("lua-criminal",player,"Convictions",host.legacy_convictions()) end'),
        'empty': 'return {initialize=function(n) host.world();return nil end}',
        'paths': default.replace('data/wordlist.txt', 'data/criminal-words.txt'),
        'module-error': 'error("criminal-world-private-marker")',
        'module-host': 'host.company_exists("Government");' + default,
        'missing-world': custom.replace('host.world();', ''),
        'double-world': custom.replace('host.world();', 'host.world();host.world();'),
        'double-role': custom.replace('host.criminal("lua-criminal")', 'host.criminal("lua-criminal");host.criminal("lua-criminal")'),
        'old-computer': custom.replace('host.criminal("lua-criminal")', 'host.criminal("10.20.30.41")'),
        'old-cypher': custom.replace('host.cypher("lua-criminal",23)', 'host.cypher("10.20.30.41",23)'),
        'double-cypher': custom.replace('host.cypher("lua-criminal",23)', 'host.cypher("lua-criminal",23);host.cypher("lua-criminal",0)'),
        'negative-cypher': custom.replace('host.cypher("lua-criminal",23)', 'host.cypher("lua-criminal",-1)'),
        'old-record': custom.replace('host.record_field("lua-criminal",player', 'host.record_field("10.20.30.41",1'),
        'unknown-record': custom.replace('host.record_field("lua-criminal",player', 'host.record_field("lua-criminal",999'),
        'unknown-person': custom.replace('host.person_id(i)', '999'),
        'missing-sort': custom.replace('host.criminal_record(id,"Tag")', 'host.criminal_record(id,"Absent")'),
        'people-host': custom.replace('host.world();', 'host.world();host.person("bad",1,"a","a","a",0,0,false);'),
        'unknown-history': custom.replace('host.world();', 'host.world();host.legacy_convictions();'),
        'late-error': custom.replace('return nil end', 'error("criminal-world-private-marker") end'),
        'bad-key': custom.replace('host.world();', 'host.world();host.resource("data/../wordlist.txt");'),
        'budget': custom.replace('host.world();', 'host.world();while true do end;'),
    }
    for name in ['feature', 'signature', 'schema', 'missing-export', 'nested-error', 'nested-budget']:
        sources[name] = custom
    for name, script in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('criminal-world-v1')
        manifest['requires'].append('computer-revelation-v1')
        d = copy.deepcopy(model['behaviors']['world.criminal']); d['script'] = 'scripts/flow.lua'
        if name == 'signature': d['exports']['initialize']['arguments'] = []
        if name == 'schema': d['state_schema'] = 1
        if name == 'missing-export': d['exports']['other'] = d['exports'].pop('initialize')
        manifest['behaviors'] = {'criminal-world': d}
        manifest['replacements'] = {'org.hackerelite.base:world.criminal': 'criminal-world'}
        if name not in ['paths', 'empty', 'module-host']:
            manifest['requires'].append('criminal-record-v1')
            d = copy.deepcopy(model['behaviors']['records.criminal']); d['script'] = 'scripts/records.lua'
            manifest['behaviors']['criminal-record'] = d
            manifest['replacements']['org.hackerelite.base:records.criminal'] = 'criminal-record'
            source = '''local function f(n,a,r)
 host.field("Name",n);host.field("Convictions","Lua "..a.."/"..r);host.field("Tag","same");host.random(7,7);return nil end
 return {generate=f,registered=function(n) return f(n,99,7) end}'''
            if name in ['nested-error', 'module-error']: source = 'error("criminal-world-private-marker")'
            if name == 'nested-budget': source = 'return {generate=function(n,a,r) while true do end end,registered=function(n) return nil end}'
            (folder / 'scripts/records.lua').write_text(source)
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(script)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite criminal world ') as directory:
        root = Path(directory)
        fixtures(root, base)
        vectors = [reference(s, collide, short) for s in [1, 12345, 0xffffffff]
                   for collide, short in [(False, False), (True, False), (False, True)]]
        write_json(root / 'vectors.json', vectors)
        command = [str(binary), str(data), str(base), str(root)]
        for suffix in [[], ['restart']]:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                      for p in (root / 'saved').rglob('*') if p.is_file()}
            result = subprocess.run([*command, *suffix], capture_output=True, text=True, timeout=120)
            assert 'criminal-world-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='', flush=True)
            assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                                  for p in (root / 'saved').rglob('*') if p.is_file()}, 'Criminal inspection wrote profile files'
