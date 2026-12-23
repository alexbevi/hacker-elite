# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent reset traversal, credential bytes/draws and selected policy scope."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from fixtures.internal_services import ConstructorRandom
from gameplay_pack_fixture import behavior_script, gameplay_pack

WORDS = b'abcdefgh\r\nab\tpassword\nx\n'


def computer(index=0, **values):
    result = {'address': f'node-{index}', 'name': f'Host {index:03}', 'role': '', 'type': 2,
              'running': True, 'writable': True,
              'systems': [[1, 2, False, False], [4, 1, True, False], [8, 3, False, True]],
              'accounts': [[900, 'reader'], [17, 'admin'], [2**63+3, 'readonly'], [29, 'readwrite']]}
    result.update(values)
    return result


def reference(computers, seed, route=None, cursor=0, words=WORDS, target=None):
    random = ConstructorRandom(seed)
    passwords, enabled, lost = [], [], []
    pool = words.split()

    def password():
        if not pool or b'\0' in words:
            raise ValueError('pool')
        if len(random.password_word(pool)) > 8:
            raise ValueError('discarded')
        value = list(random.password_word(pool)[:8])
        value += [0] * (8-len(value))
        for _ in range(random.scaled(5)):
            index = random.scaled(8)
            value[index] = 97 + random.scaled(26)
        if 0 in value:
            value = value[:value.index(0)]
        return bytes(value).decode('ascii')

    def reset(index):
        c = computers[index]
        names = ['admin'] if c['type'] in [2, 4] else (
            ['admin', 'readwrite', 'readonly'] if c['type'] == 0 and (
                c['address'] in ['653.76.235.432', '785.234.87.124', '443.65.765.2'] or
                c['role'] in ['social-security', 'academic', 'criminal']) else [])
        for name in names:
            matches = [a for a in c['accounts'] if a[1] == name]
            if not matches or not c['writable']:
                raise ValueError('account')
            passwords.append([index, matches[0][0], password()])
        for s, system in enumerate(c['systems']):
            if not system[2]:
                if not c['writable']:
                    raise ValueError('readonly')
                enabled.append([index, s])
        return bool(names)

    if target is not None:
        reset(target)
    elif route is not None:
        for counter in range(cursor-(len(route)-1)//2, -1, -1):
            c, account = route[len(route)-counter-1]
            if account != -1:
                if c is None:
                    raise ValueError('unknown')
                if reset(c):
                    lost.append(c)
    else:
        tree = []
        for i, c in enumerate(computers):
            tree.append([None, None])
            if i:
                node = 0
                while True:
                    side = 0 if c['name'].encode() <= computers[node]['name'].encode() else 1
                    if tree[node][side] is None:
                        tree[node][side] = i
                        break
                    node = tree[node][side]

        def visit(i):
            if i is None:
                return
            c = computers[i]
            if not c['running']:
                raise ValueError('offline')
            if any(not s[2] for s in c['systems']):
                reset(i)
            visit(tree[i][0])
            visit(tree[i][1])
        if tree:
            visit(0)
    return {'passwords': passwords, 'enabled': enabled, 'lost': lost, 'after': random.state}


def vectors():
    result = []

    def add(computers, seed, route=None, cursor=0, words=WORDS, target=None):
        expected = reference(computers, seed, route, cursor, words, target)
        result.append({'computers': computers, 'seed': seed, 'route': route, 'cursor': cursor,
                       'words': words.decode('ascii'), 'target': target, 'expected': expected})
        if target is not None:
            staged = copy.deepcopy(computers)
            for system in staged[target]['systems']: system[2] = True
            result[-1]['second'] = reference(staged, expected['after'], words=words, target=target)

    for seed in [*range(1, 257), 0x80000000, 0xffffffff]:
        add([computer()], seed)
    for address in ['653.76.235.432', '785.234.87.124', '443.65.765.2']:
        for seed in [1, 12345, 0xffffffff]:
            add([computer(type=0, address=address)], seed)
    add([computer(type=4)], 12345)
    add([computer(i, name=name, type=2 if i % 2 else 4)
         for i, name in enumerate(['M', 'B', 'Z', 'A', 'C', 'B', 'Zoë', 'Éclair'])], 12345)
    for size in range(2, 9):
        cs = [computer(i, type=2 if i % 2 else 4) for i in range(size-1)]
        for cursor in range(size):
            for valid in [False, True]:
                route = [[None, -1]] + [[i, i % 3 if valid else -1] for i in range(size-1)]
                add(cs, 12345, route, cursor)
    route = [[None, -1]] + [[i, 1] for i in range(255)]
    add([computer(i) for i in range(255)], 12345, route, len(route) - 1, words=b'a')
    for kind in [0, 2, 4, 8]:
        for seed in [1, 12345, 0xffffffff]:
            for running in [False, True]:
                cs = [computer(), computer(1, type=kind, running=running,
                      systems=[[1, 2, True, True], [4, 1, False, False]])]
                add(cs, seed, target=1)
    for address in ['653.76.235.432', '785.234.87.124', '443.65.765.2']:
        for seed in [*range(1, 33), 0xffffffff]:
            add([computer(type=0, address=address)], seed, target=0)
    for kind in [1, 16, 32, 2**31-1]:
        for seed in [1, 12345, 0xffffffff]:
            add([computer(type=kind, running=False)], seed, target=0)
    add([computer(type=8, accounts=[], systems=[])], 12345, target=0)
    add([computer(systems=[[1, 2, True, True]])], 12345, target=0)
    add([computer(i) for i in range(256)], 0xffffffff, target=255)
    add([], 12345)
    add([computer(type=8, accounts=[])], 12345)
    add([computer(type=0, name='', systems=[[4, 1, True, False]], writable=False, accounts=[])], 12345,
        [[None, -1], [0, 2]], 0)
    add([computer(i, systems=[[j % 9, j % 6, False, j % 2 == 0] for j in range(64)]) for i in range(256)],
        0xffffffff, words=b'a')
    for seed in range(1, 1000):
        try:
            expected = reference([computer()], seed, words=b'a 123456789')
        except ValueError:
            continue
        if len(expected['passwords'][0][2]) == 8:
            add([computer()], seed, words=b'a 123456789')
            break
    return result


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = behavior_script(base, 'world.security-reset').read_text()
    custom = '''local function change()
host.password(0,host.account_index(0,"reader"),"Lua β");host.enable(0,2);host.random(7,7);return nil end
return {change_codes=change,check=function(i)return nil end,sweep=change,disconnect=function(c) host.lost_login(0);return change() end,
next_deadline=function(d,i) return i and d+3 or d+7 end}'''
    scripts = {
        'custom': custom,
        'restore-flag': default.replace('sweep=sweep', '''sweep=function()
            host.log_set_suspicion(0, 0, 2, "paired")
            assert(host.log_suspicion(0, 0) == 2)
            host.log_set_suspicion(0, 0, 0, "paired")
            assert(host.log_suspicion(0, 0) == 0)
            return nil
        end'''),
        'paths': default.replace('data/wordlist.txt', 'data/lua-reset.txt'),
        'empty': 'return {check=function(i)return nil end,sweep=function()return nil end,disconnect=function(c)return nil end,next_deadline=function(d,i)return d+1 end}',
        'fresh': 'local n=0;local function f() n=n+1;host.password(0,0,tostring(n));return nil end;return {change_codes=f,check=function(i)return nil end,sweep=f,disconnect=f,next_deadline=function(d,i)n=n+1;return d+n end}',
        'module-host': 'host.computer_count();' + default,
    }
    for name, body in {
        'bad-computer': 'host.enable_all(256)',
        'bad-account': 'host.password(0,99,"x")',
        'bad-system': 'host.enable(0,64)',
        'duplicate-password': 'host.password(0,0,"one");host.password(0,0,"two")',
        'duplicate-enable': 'host.enable(0,0);host.enable_all(0)',
        'empty-password': 'host.password(0,0,"")',
        'large-password': 'host.password(0,0,string.rep("x",64))',
        'nul-password': 'host.password(0,0,string.char(0))',
        'utf8-password': 'host.password(0,0,string.char(255))',
        'sweep-route': 'host.route_count()',
        'sweep-lost': 'host.lost_login(0)',
        'late-error': 'host.password(0,0,"secret");host.enable_all(0);error("reset-private-marker")',
        'bad-key': 'host.resource("data/../wordlist.txt")',
        'outside-key': 'host.resource("graphics/wordlist.txt")',
        'absolute-key': 'host.resource("/data/wordlist.txt")',
        'big-resource': 'host.resource("data/large.txt")',
        'resource-limit': 'for i=1,9 do host.resource("data/"..i..".txt") end',
        'ui': 'host.present("success")',
        'bank': 'host.bank("target",1)',
        'random-range': 'host.random(2,1)',
        'random-overflow': 'host.random(0,2147483648)',
        'budget': 'while true do end',
        'heap': 'local x=string.rep("x",9000000);error(x)',
    }.items():
        scripts[name] = 'local function f() '+body+';return nil end;return {change_codes=f,check=function(i)return nil end,sweep=f,disconnect=function(c)return nil end,next_deadline=function(d,i)return d+1 end}'
    scripts['return'] = 'return {change_codes=function(i)return true end,check=function(i)return nil end,sweep=function()return true end,disconnect=function(c)return nil end,next_deadline=function(d,i)return d+1 end}'
    for name, body in {'unknown-name': 'host.computer_name(0)', 'unknown-compare': 'host.name_compare(0,0)'}.items():
        scripts[name] = 'return {check=function(i)return nil end,sweep=function()return nil end,disconnect=function(c) '+body+';return nil end,next_deadline=function(d,i)return d+1 end}'
    for name, body in {'deadline-zero': 'return 0', 'deadline-equal': 'return d', 'deadline-overflow': 'return 4294967296',
                       'deadline-host': 'host.random(0,1);return d+1'}.items():
        scripts[name] = 'return {check=function(i)return nil end,sweep=function()return nil end,disconnect=function(c)return nil end,next_deadline=function(d,i) '+body+' end}'
    for name, body in {
        'codes-other': 'host.password(i,0,"private");host.enable_all(1-i)',
        'codes-logs': 'host.log_extent(i)',
        'codes-route': 'host.route_count()',
        'codes-lost': 'host.lost_login(i)',
        'codes-late': 'reset(i);error("reset-private-marker")',
        'codes-budget': 'reset(i);while true do end',
        'codes-return': 'return true',
        'codes-missions': 'host.player_mission_count()',
        'codes-child': 'host.check_computer(i)',
    }.items():
        scripts[name] = default.replace('reset(i); return nil', body + (';return nil' if not body.startswith('return') else ''))
    for name in ['feature', 'old-feature', 'missing-codes', 'codes-signature', 'schema', 'signature', 'extra-export', 'no-gameplay']:
        scripts[name] = default
    for name, source in scripts.items():
        if 'change_codes' not in source:
            source = source.replace('return {check=', 'return {change_codes=function(i)return nil end,check=')
        folder = root / name
        manifest = gameplay_pack(folder)
        if name != 'feature': manifest['requires'].append('security-reset-v2' if name == 'old-feature' else 'security-reset-v3')
        if name == 'no-gameplay': manifest['requires'].remove('behaviors-v1')
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        d = copy.deepcopy(model['behaviors']['world.security-reset']); d['script'] = 'scripts/flow.lua'
        if name == 'schema': d['state_schema'] = 1
        if name == 'signature': d['exports']['disconnect']['arguments'] = []
        if name == 'missing-codes': del d['exports']['change_codes']
        if name == 'codes-signature': d['exports']['change_codes']['result'] = 'boolean'
        if name == 'extra-export': d['exports']['extra'] = d['exports']['sweep']
        manifest['behaviors'] = {'reset': d}
        manifest['replacements'] = {'org.hackerelite.base:world.security-reset': 'reset'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite reset rules ') as directory:
        root = Path(directory)
        fixtures(root, base)
        write_json(root / 'vectors.json', vectors())
        write_json(root / 'paths.json', reference([computer()], 12345, words=b'lua'))
        result = subprocess.run([str(binary), str(data), str(base), str(root)], cwd=root,
                                capture_output=True, text=True, timeout=150)
        assert 'reset-private-marker' not in result.stdout + result.stderr
        print(result.stdout, end='')
        assert result.returncode == 0, result.stderr
