# SPDX-License-Identifier: GPL-3.0-or-later
"""Social world candidates, independent ordering/RNG and process restoration."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from social_security_record import expected as social

PEOPLE = [('Zed Human', 0), ('Ada Human', 21), ('Zoë Human', 150)]


def reference(seed, collide=False):
    state = seed

    def draw(low, high):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return low + ((state * 0xDEADBF03) & 0xffffffff) % (high - low + 1)

    first = draw(0, 592), draw(0, 313)
    occupied = first if collide else (2, 2)
    x, y = first
    for attempt in range(33):
        if attempt:
            x, y = draw(0, 592), draw(0, 313)
        if abs(x - occupied[0]) > 1 or abs(y - occupied[1]) > 1:
            break
    records = []
    for name, security in [('admin', 1), ('readwrite', 2), ('readonly', 4)]:
        records.append({'id': len(records) + 1, 'fields': {'Name': name,
                        'Password': ['alpha', 'bravo', 'charlie'][draw(0, 2)],
                        'Security': str(security), 'Social Security': '-1'}})
    for name, age in PEOPLE:
        expected = social(state, age)
        state = expected['after']
        fields = expected['fields']; fields['Name'] = name
        entry = {'id': len(records) + 1, 'fields': fields}
        index = next((i for i, r in enumerate(records)
                      if r['fields']['Social Security'] > fields['Social Security']), len(records))
        records.insert(index, entry)
    player = {'id': 7, 'fields': {'Name': 'Agent', 'D.O.B': '24 - 3 - 1989',
              'Social Security': '14011401', 'Marital Status': 'Single', 'Personal Status': 'Self-Employed'}}
    index = next((i for i, r in enumerate(records) if r['fields']['Name'] > 'Agent'), len(records))
    records.insert(index, player)
    return {'seed': seed, 'occupied': occupied, 'x': x, 'y': y, 'after': state, 'records': records}


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = (base / 'scripts/world_population.lua').read_text()
    custom = '''local text="org.hackerelite.base:world.population.identity"
local function social(n)
host.world();host.company("Lua Civic Owner","","",0,0,0,0,false)
host.computer("lua-social","Lua Civic Store","Lua Civic Owner",text,text,20,30,true,1,false,0,9,0,17,true,true)
host.system("lua-social",1,2,false);host.account("lua-social","admin","custom-private-password",1)
host.account_field("lua-social","admin","Social Security","-1");host.account_field("lua-social","admin","Tag","!")
host.social("lua-social")
for i=host.person_count()-1,0,-1 do
 local id=host.person_id(i)
 if host.person_age(id)>=21 and host.person_name(id)~="" then host.social_record(id,"Tag") end
end
host.social_registered_record("Name");return nil
end
return {initialize=function(n) host.world();return nil end,social_security=social}'''
    sources = {
        'custom': custom,
        'empty': 'local function f(n) host.world();return nil end;return {initialize=f,social_security=f}',
        'paths': default.replace('data/wordlist.txt', 'data/social-words.txt'),
        'opening-error': default.replace('host.social_registered_record("Name")', 'host.social_registered_record("Name");host.resource("data/social-stage-complete.txt");error("social-world-private-marker")'),
        'module-error': 'error("social-world-private-marker")',
        'module-host': 'host.company_exists("Government");' + default,
        'missing-world': custom.replace('host.world();', ''),
        'double-world': custom.replace('host.world();', 'host.world();host.world();'),
        'double-role': custom.replace('host.social("lua-social")', 'host.social("lua-social");host.social("lua-social")'),
        'old-computer': custom.replace('host.social("lua-social")', 'host.social("10.20.30.41")'),
        'old-account': custom.replace('host.social("lua-social")', 'host.account_field("10.20.30.41","admin","Extra","bad")'),
        'unknown-person': custom.replace('host.person_id(i)', '999'),
        'unknown-account': custom.replace('"admin","Tag"', '"missing","Tag"'),
        'missing-sort': custom.replace('host.social_record(id,"Tag")', 'host.social_record(id,"Absent")'),
        'people-host': custom.replace('host.world();', 'host.world();host.person("bad",1,"a","a","a",0,0,false);'),
        'late-error': custom.replace('host.social_registered_record("Name");return nil', 'host.social_registered_record("Name");error("social-world-private-marker")'),
        'bad-key': custom.replace('host.world();', 'host.world();host.resource("data/../wordlist.txt");'),
        'budget': custom.replace('host.world();', 'host.world();while true do end;'),
    }
    for name in ['feature', 'retired', 'signature', 'schema', 'missing-export', 'nested-error']:
        sources[name] = custom
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['requires'].append('computer-revelation-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature':
            feature = 'world-population-v3' if name in ['paths', 'opening-error', 'module-host'] else 'world-population-v2'
            manifest['requires'].append('world-population-v1' if name == 'retired' else feature)
        d = copy.deepcopy(model['behaviors']['world.population']); d['script'] = 'scripts/flow.lua'
        if name == 'signature': d['exports']['social_security']['arguments'] = []
        if name == 'schema': d['state_schema'] = 1
        if name == 'missing-export': del d['exports']['social_security']
        manifest['behaviors'] = {'population': d}
        manifest['replacements'] = {'org.hackerelite.base:world.population': 'population'}
        if name not in ['paths', 'empty', 'module-host', 'opening-error']:
            manifest['requires'].append('social-security-record-v1')
            d = copy.deepcopy(model['behaviors']['records.social-security']); d['script'] = 'scripts/records.lua'
            manifest['behaviors']['social'] = d
            manifest['replacements']['org.hackerelite.base:records.social-security'] = 'social'
            script = '''local function f(n,a)
host.field("Name",n);host.field("Social Security","Z-number");host.field("Personal Status","Lua "..tostring(a));
host.field("Tag","same");host.random(7,7);return nil end
return {generate=f,registered=function(n) return f(n,99) end}'''
            if name in ['nested-error', 'module-error']: script = 'error("social-world-private-marker")'
            (folder / 'scripts/records.lua').write_text(script)
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite social world ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'vectors.json', [reference(12345), reference(0xffffffff), reference(12345, True)])
        command = [str(binary), str(data), str(base), str(root)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=120)
        assert 'social-world-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='', flush=True)
        assert result.returncode == 0, result.stderr
        before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                  for p in (root / 'saved').rglob('*') if p.is_file()}
        result = subprocess.run([*command, 'restart'], capture_output=True, text=True, timeout=120)
        assert 'social-world-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
        assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                          for p in (root / 'saved').rglob('*') if p.is_file()}, 'Social reopening wrote profile files'
