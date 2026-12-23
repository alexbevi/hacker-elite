# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent simple/complex password draws and missing-only opening."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from security_reset import WORDS


def reference(kinds, seed, words=WORDS):
    state = seed
    pool = words.split()
    capacity = ((len(pool) + 99) // 100) * 100

    def scaled(bound):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0x7fffffff) * bound // (1 << 31)
    def password_word():
        while True:
            slot = scaled(capacity)
            if slot < len(pool):
                return pool[slot]

    passwords = []
    for kind in kinds:
        if kind == 'internic':
            value = password_word()
        else:
            assert len(password_word()) <= 8
            value = list(password_word()[:8])
            value += [0]*(8-len(value))
            for _ in range(scaled(5)):
                index = scaled(8)
                value[index] = 97 + scaled(26)
            value = bytes(value).split(b'\0',1)[0]
        passwords.append(value.decode('ascii'))
    return {'seed':seed,'passwords':passwords,'after':state}


def fixtures(root, base):
    model = json.loads((base/'manifest.json').read_text())
    valid = 'for i=0,n-1 do host.password(i,i==0 and "" or "Lua é",i==0 and -2147483648 or 2147483647) end'
    sources = {
        'custom':valid, 'signature':valid, 'schema':valid, 'feature':valid,
        'module-error':None, 'module-host':valid,
        'late-error':'host.password(0,"password-challenge-private",7);host.random31();error("password-challenge-private")',
        'missing':'host.random31()',
        'duplicate':valid+';host.password(0,"duplicate",70)',
        'negative-index':'host.password(-1,"secret",70)',
        'foreign-index':'host.password(n,"secret",70)',
        'long':valid.replace('i==0 and "" or "Lua é"','string.rep("x",64)'),
        'nul':valid.replace('i==0 and "" or "Lua é"','"a"..string.char(0).."b"'),
        'utf8':valid.replace('i==0 and "" or "Lua é"','string.char(255)'),
        'overflow':valid.replace('i==0 and -2147483648 or 2147483647','2147483648'),
        'return':valid, 'host':'host.agent_code()',
        'path':'host.resource("data/../outside")',
        'resource-limit':'for i=1,9 do host.resource("data/key"..i) end',
        'budget':'while true do end',
    }
    for name, body in sources.items():
        folder = root/name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base':model['version']}
        if name != 'feature': manifest['requires'].append('initialized-computers-v3')
        rule = copy.deepcopy(model['behaviors']['world.initialized-computers'])
        rule['script'] = 'scripts/flow.lua'
        if name == 'signature':rule['exports']['password_challenges']['arguments'] = ['boolean']
        if name == 'schema':rule['state_schema'] = 1
        manifest['behaviors'] = {'initialized':rule}
        manifest['replacements'] = {'org.hackerelite.base:world.initialized-computers':'initialized'}
        write_json(folder/'manifest.json',manifest)
        source = 'error("password-challenge-private")' if body is None else (
            'return {initialize=function(n)return nil end,administration_cypher=function()return 300 end,'
            'password_challenges=function(n) '+body+';return '+('1' if name=='return' else 'nil')+' end}')
        if name == 'module-host':source = 'host.password_kind(0);'+source
        (folder/'scripts/flow.lua').write_text(source)
    initializer = behavior_script(base, 'world.initialized-computers').read_text()
    inter_nic = 'host.password_challenge(internic, challenge("internic"))'
    bank = 'host.password_challenge(bank, challenge("bank"))'
    for name, script in {
        'birth-baseline': initializer,
        'birth-custom': initializer.replace(inter_nic, 'host.password_challenge(internic, "Lua directory", 81)'),
        'birth-duplicate': initializer.replace(inter_nic, inter_nic + '; ' + inter_nic),
        'birth-foreign': initializer.replace(bank, 'host.password_challenge(internal, "wrong role", 96)'),
    }.items():
        folder = root/name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base':model['version']}
        manifest['requires'] += ['initialized-computers-v3', 'computer-revelation-v1',
                                 'fixed-world-opening-v1', 'fixed-gateway-opening-v1']
        rule = copy.deepcopy(model['behaviors']['world.initialized-computers'])
        rule['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'initialized':rule}
        manifest['replacements'] = {'org.hackerelite.base:world.initialized-computers':'initialized'}
        write_json(folder/'manifest.json',manifest)
        (folder/'scripts/flow.lua').write_text(script)
    kinds = ['bank','bank','internic']
    seeds = [1,2,12345,0xffffffff,*range(10,110)]
    write_json(root/'vectors.json',[reference(kinds,seed) for seed in seeds])
    write_json(root/'birth-vectors.json',[reference(['internic','bank','bank'],seed) for seed in seeds])
    write_json(root/'birth-custom-vector.json',reference(['bank','bank'],12345))
    (root/'words.bin').write_bytes(WORDS)
    large = (b'a\r\nb\tc\f' * 11000)[:65536]
    (root/'large-words.bin').write_bytes(large)
    maximum = {}
    max_kinds = ["bank","bank","bank","internic"]
    for count in range(4,257):
        expected = reference(max_kinds+['bank']*(count-4),12345,large)
        maximum[str(count)] = {'after':expected['after'],'last':expected['passwords'][-1]}
    write_json(root/'maximum.json',maximum)
    unique = b'\n'.join(bytes(word) for word in itertools.islice(itertools.product(b'abcdefghijklmnopqrstuvwxyz',repeat=3),16384))+b'\n'
    assert len(unique)==65536
    (root/'unique-words.bin').write_bytes(unique)
    expected = reference(max_kinds+['bank']*251,12345,unique)
    write_json(root/'unique.json',{'after':expected['after'],'last':expected['passwords'][-1]})
    expected = reference(max_kinds + ['bank'] * 251, 12345, b'a')
    write_json(root/'one-word.json', {'after': expected['after'], 'last': expected['passwords'][-1]})


if __name__ == '__main__':
    binary,data,base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite passwords ') as directory:
        root = Path(directory);fixtures(root,base)
        command = [str(binary),str(data),str(base),str(root)]
        subprocess.run(command,check=True,timeout=180)
        before = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in (root/'saved').iterdir()}
        subprocess.run([*command,'--restart'],check=True,timeout=60)
        after = {p.name:(p.read_bytes(),p.stat().st_mtime_ns) for p in (root/'saved').iterdir()}
        assert before == after,'Known password opening rewrote saved bytes/timestamps'
