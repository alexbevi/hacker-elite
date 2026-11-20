# SPDX-License-Identifier: GPL-3.0-or-later
"""Population order, numeric fields, selected content and restart ownership."""
import copy
from fractions import Fraction as F
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from academic_record import expected as academic
from catalog_fixture import write_json
from extended_float import rounded
from gameplay_pack_fixture import gameplay_pack


def reference(seed):
    state, occupied = seed, [(2, 2)]
    people, computers, records = [], [], []
    surnames = [f'Surname{i}' for i in range(160)]
    aliases = [f'Alias{i}' for i in range(80)]
    words = ['alpha', 'bravo', 'charlie']

    def draw(lo, hi):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return lo + ((state * 0xDEADBF03) & 0xffffffff) % (hi - lo + 1)

    def normal(mean, variation):
        e = lambda x: rounded(F(x), 64)
        total = F(0)
        for _ in range(12):
            last = e(total + F(draw(0, 0x7fffffff), 1 << 31))
            total = rounded(last, 24, -126)
        value = e(e(e(F(variation) / 3) * e(last - 6)) + mean)
        if value < mean - variation: value = F(mean - variation)
        if value > mean + variation: value = F(mean + variation)
        return int(value)

    def position():
        for _ in range(33):
            x, y = draw(0, 592), draw(0, 313)
            if all(abs(x - a) > 1 or abs(y - b) > 1 for a, b in occupied): break
        return x, y

    def location():
        x, y = position()
        ip = '.'.join(str(draw(0, 999)) for _ in range(4)).split('.')
        return '.'.join(reversed(ip)), x, y

    def computer(address, x, y, name, owner, kind, speed, action, difficulty, listed, targetable):
        occupied.append((x, y))
        value = dict(address=address, x=x, y=y, name=name, owner=owner, kind=kind,
                     speed=speed, action=action, difficulty=difficulty, listed=listed, targetable=targetable)
        computers.append(value)
        return value

    def account(name, security):
        fields = dict(Name=name, Password=words[draw(0, 2)], Security=str(security))
        records.append(dict(id=len(records) + 1, fields=fields))

    public, x, y = location()
    computer(public, x, y, 'Government Public Access Server', 'Government', 1,
             normal(-1, F.from_float(float.fromhex('-0x1.99999ap-4'))), 0, 0, True, True)
    internal, x, y = location()
    machine = computer(internal, x, y, 'Government Internal Services Machine', 'Government', 2,
                       normal(15, F(3, 2)), 5, normal(45, F(27, 4)), True, True)
    machine['capacity'] = normal(100, 40)
    machine['password'] = words[draw(0, 2)]
    x, y = position()
    computer('443.65.765.2', x, y, 'International Academic Database', 'Government', 0, 35, 3, 90, True, False)
    for name, level in [('admin', 1), ('readwrite', 2), ('readonly', 4)]: account(name, level)

    def name():
        first = ['Ada', 'Robin'][draw(0, 1)]
        return first + ' ' + surnames.pop(draw(0, len(surnames) - 1))

    for index in range(80):
        agent = index >= 50
        if agent: name()
        human = name()
        handle = None
        if agent:
            aliases.pop(draw(0, len(aliases) - 1))
            handle = aliases.pop(draw(0, len(aliases) - 1))
        home, x, y = location()
        computer(home, x, y, human + "'s Personal Computer", human, 16, 0, 1, 0, False, False)
        x, y = position()
        digits = ''.join(str(draw(0, 9)) for _ in range(10))[::-1]
        phone = '(0' + digits[:4] + ')' + digits[4:]
        computer(phone, x, y, human + "'s Voice Phone System", human, 32, 0, 1, 0, False, False)
        age, photo, voice = normal(30, 10 if agent else 20), draw(0, 20), draw(1, 4)
        rank = normal(7, 7) if agent else None
        people.append(dict(id=index + 1, name=human, home=home, phone=phone, age=age,
                           photo=photo, voice=voice, handle=handle, rank=rank))
        fields = academic(state, age)
        state = fields['after']
        fields = fields['fields']
        fields['Name'] = human
        entry = dict(id=index + 4, fields=fields)
        before = next((i for i, r in enumerate(records) if r['fields']['Name'] > human), len(records))
        records.insert(before, entry)
    fields = dict(Name='Agent', IQ='172', College='Maths    -   A\nPhysics    -    A\nElectronics    -   A\nComputing    -    A',
                  University='Computer Science, Class 1', Other='Registered Uplink Agent')
    before = next((i for i, r in enumerate(records) if r['fields']['Name'] > 'Agent'), len(records))
    records.insert(before, dict(id=84, fields=fields))
    return dict(seed=seed, after=state, people=people, computers=computers, records=records,
                pools=dict(forenames='Ada\nRobin', surnames='\n'.join(surnames), aliases='\n'.join(aliases)))


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = (base / 'scripts/world_population.lua').read_text()
    custom = """local text='org.hackerelite.base:world.population.identity'
return {initialize=function(registered)
host.world();host.company('Lua Academy','','',0,0,0,0,false)
for i=1,3 do host.computer('lua-'..i,'Lua Computer '..i,'Lua Academy',text,text,i*10,i*10,false,1,false,0,0,0,0,true,true) end
host.academic('lua-1')
local id=host.person('Scripted Learner',88,'lua-2','lua-2','lua-3',7,8,true)
host.agent(id,'LuaHandle',42);host.academic_record(id);host.registered_record();return nil
end,social_security=function(n) host.world();return nil end}"""
    sources = {'custom': custom, 'empty': 'return {initialize=function(n) host.world();return nil end,social_security=function(n) host.world();return nil end}',
               'paths': default.replace('data/fornames.txt', 'data/custom-first.txt').replace('data/surnames.txt', 'data/custom-last.txt'),
               'module-error': 'error("population-private-marker")',
               'missing-world': custom.replace('host.world();', ''),
               'double-world': custom.replace('host.world();', 'host.world();host.world();'),
               'module-host': 'host.world();' + custom,
               'double-role': custom.replace("host.academic('lua-1')", "host.academic('lua-1');host.academic('lua-2')"),
               'social-host': custom.replace("host.academic('lua-1')", "host.social('lua-1')"),
               'old-computer': custom.replace("host.academic('lua-1')", "host.academic('10.20.30.41')"),
               'unknown-person': custom.replace('host.academic_record(id)', 'host.academic_record(99)'),
               'duplicate-agent': custom.replace("host.agent(id,'LuaHandle',42)", "host.agent(id,'LuaHandle',42);host.agent(id,'Again',1)"),
               'bad-age': custom.replace('Learner\',88', 'Learner\',151'),
               'dangling': custom.replace("'lua-3',7,8", "'unknown',7,8"),
               'late-error': custom.replace('host.registered_record();return nil', 'host.registered_record();error("population-private-marker")'),
               'bad-key': custom.replace('host.world();', 'host.world();host.resource("data/../fornames.txt");'),
               'budget': 'return {initialize=function(n) while true do end end,social_security=function(n) host.world();return nil end}',
               'retired-feature': custom, 'missing-export': 'return {initialize=function(n) host.world();return nil end}',
               'feature': custom, 'schema': custom, 'signature': custom, 'nested-error': custom}
    capture = 'host.capture_naming_pools("Captured\\nPool", "", "Alias Alias")'
    naming = {
        'named-custom': custom.replace('host.registered_record();return nil', 'host.registered_record();' + capture + ';return nil'),
        'naming-missing': custom,
        'naming-module': 'host.naming_known();' + custom,
        'naming-before-world': custom.replace('host.world();', 'host.naming_known();host.world();'),
        'naming-unknown': custom.replace('host.world();', 'host.world();host.naming_pool("forenames");'),
        'naming-double': custom.replace('host.world();', 'host.world();' + capture + ';' + capture + ';'),
        'naming-large': custom.replace('host.world();', 'host.world();host.capture_naming_pools(string.rep("x",65537),"","");'),
        'naming-nul': custom.replace('host.world();', 'host.world();host.capture_naming_pools(string.char(0),"","");'),
        'naming-utf8': custom.replace('host.world();', 'host.world();host.capture_naming_pools("","",string.char(255));'),
        'naming-late-error': custom.replace('host.world();', 'host.world();' + capture + ';error("population-private-marker");'),
        'naming-budget': custom.replace('host.world();', 'host.world();' + capture + ';while true do end;'),
        'naming-cancel': custom.replace('host.world();', 'host.world();' + capture + ';host.resource("data/cancel.txt");'),
        'naming-social': custom.replace('social_security=function(n) host.world();', 'social_security=function(n) host.world();' + capture + ';'),
        'naming-v2-host': custom.replace('host.world();', 'host.world();' + capture + ';'),
        'naming-bad-kind': custom.replace('host.world();', 'host.world();host.naming_pool("unknown");')}
    sources.update(naming)
    for name, source in sources.items():
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'].append('computer-revelation-v1')
        if name != 'feature':
            feature = 'world-population-v3' if name == 'paths' or (name in naming and name != 'naming-v2-host') else 'world-population-v2'
            manifest['requires'].append('world-population-v1' if name == 'retired-feature' else feature)
        declaration = copy.deepcopy(model['behaviors']['world.population'])
        declaration['script'] = 'scripts/flow.lua'
        if name == 'schema': declaration['state_schema'] = 1
        if name == 'signature': declaration['exports']['initialize']['arguments'] = []
        manifest['behaviors'] = {'population': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.population': 'population'}
        if name in ['custom', 'named-custom', 'nested-error', 'module-error']:
            manifest['requires'].append('academic-record-v1')
            academic_decl = copy.deepcopy(model['behaviors']['records.academic'])
            academic_decl['script'] = 'scripts/records.lua'
            manifest['behaviors']['academic'] = academic_decl
            manifest['replacements']['org.hackerelite.base:records.academic'] = 'academic'
            script = 'local function f(n,a) host.field("Name",n);host.field("IQ","314");host.field("Other","Lua");host.random(7,7);return nil end;return {generate=f,registered=f}'
            if name not in ['custom', 'named-custom']: script = 'error("population-private-marker")'
            (folder / 'scripts/records.lua').write_text(script)
        if name in ['custom', 'named-custom']:
            manifest['requires'].append('actor-ratings-v1')
            ratings=copy.deepcopy(model['behaviors']['world.actor-ratings']);ratings['script']='scripts/ratings.lua'
            ratings['exports'].pop('preserve_history', None)
            ratings['exports']['create']['function']='create';ratings['exports']['prepare']['function']='prepare'
            manifest['behaviors']['ratings']=ratings;manifest['replacements']['org.hackerelite.base:world.actor-ratings']='ratings'
            (folder/'scripts/ratings.lua').write_text('return {create=function(kind,rank) host.set("uplink",kind=="agent" and rank or 0);host.set("uplink_score",kind=="agent" and 777 or 0);host.set("neuromancer",0);host.set("neuromancer_score",0);host.set("credit",kind=="agent" and rank or 0);return nil end,prepare=function(k)return nil end}')
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)
    folder=root/'actor-failure';manifest=gameplay_pack(folder)
    manifest['dependencies']={'org.hackerelite.base':model['version']};manifest['requires'].append('actor-ratings-v1')
    ratings=copy.deepcopy(model['behaviors']['world.actor-ratings']);ratings['script']='scripts/flow.lua'
    ratings['exports'].pop('preserve_history', None)
    ratings['exports']['create']['function']='create';ratings['exports']['prepare']['function']='prepare'
    manifest['behaviors']={'ratings':ratings};manifest['replacements']={'org.hackerelite.base:world.actor-ratings':'ratings'}
    write_json(folder/'manifest.json',manifest)
    (folder/'scripts/flow.lua').write_text('return {create=function(k,r)host.set("credit",3);error("population-private-marker") end,prepare=function(k)return nil end}')



if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite population ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        write_json(root / 'vectors.json', [reference(seed) for seed in [12345, 0xffffffff]])
        command = [str(binary), str(data), str(base), str(root)]
        result = subprocess.run(command, capture_output=True, text=True, timeout=120)
        print(result.stdout, end='')
        assert 'population-private-marker' not in result.stdout + result.stderr
        assert result.returncode == 0, result.stderr
        before = {str(p.relative_to(root / 'state')): (p.read_bytes(), p.stat().st_mtime_ns)
                  for p in (root / 'state').rglob('*') if p.is_file()}
        subprocess.run(command + ['restart'], check=True, timeout=120)
        after = {str(p.relative_to(root / 'state')): (p.read_bytes(), p.stat().st_mtime_ns)
                 for p in (root / 'state').rglob('*') if p.is_file()}
        assert before == after, 'Restoration wrote profile files'
