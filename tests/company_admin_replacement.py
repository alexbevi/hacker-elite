# SPDX-License-Identifier: GPL-3.0-or-later
"""Status and load-repair policy against independent reverse tree traversal."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from company_administrators import COMPANIES, preorder
from person_factory import reference as birth

ACTORS = ['internal@Fixture Company.net', 'Saved owner é', 'PLAYER', 'Other owner', 'Zed', 'Ada']
NAMES = {'person': 'Saved owner é', 'mailbox': ACTORS[0], 'player': 'PLAYER'}


def names(target):
    return [target, '', target, 'Other owner', target, 'Unknown admin', '', 'Unresolved captured name']


def reference(seed, actor='person', status=1, mailbox=False, other_status=0, mailbox_status=0, repair=False):
    state = seed
    statuses = dict(zip(ACTORS, [mailbox_status, 0, 17, other_status, 0, 0]))
    target = NAMES[actor]
    if repair: statuses[NAMES['person']] = 1
    else: statuses[target] = status
    admins = dict(zip(COMPANIES, names(NAMES['person'] if repair else target)))
    if repair: admins['Uplink'] = ACTORS[0]
    eligible = [name for name in preorder(ACTORS) if name != 'PLAYER' and
                (name != ACTORS[0] or mailbox) and statuses[name] == 0]
    def draw(count):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0xffffffff) % count
    if repair or status != 0:
        for company in reversed(preorder(COMPANIES)):
            owner = admins[company]
            invalid = owner in statuses and statuses[owner] != 0 if repair else owner == target
            if invalid: admins[company] = eligible[draw(len(eligible))]
    return dict(after=state, administrators=[[company, admins[company]] for company in COMPANIES])


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    custom = '''return {
replace=function(name,status)
assert(host.person_status(host.person_named(name))==status)
host.set_administrator(0,'Lua replacement '..tostring(status));return nil end,
repair=function()host.set_administrator(0,'Lua repair');return nil end}'''
    variants = {'custom': custom, 'module-error': 'error("replacement-private-marker")',
                'module-host': 'host.administrator_name(0);' + custom}
    for name, body in {
        'double': 'host.set_administrator(0,"first");host.set_administrator(0,"second")',
        'outside': 'host.set_administrator(256,"outside")',
        'negative': 'host.administrator_name(-1)',
        'large': 'host.set_administrator(0,string.rep("x",128))',
        'nul': 'host.set_administrator(0,string.char(0))',
        'utf8': 'host.set_administrator(0,string.char(255))',
        'initializer-host': 'host.capture_administrator(0,"forbidden")',
        'status-write': 'host.set_person_status(7,0)',
        'late-error': 'host.set_administrator(0,"pending");host.random(7,7);error("replacement-private-marker")',
        'budget': 'host.set_administrator(0,"pending");while true do end',
    }.items():
        variants[name] = 'local function f() ' + body + ';return nil end;return {replace=f,repair=f}'
    for name in ['feature', 'signature', 'schema']: variants[name] = custom
    for name, source in variants.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('company-admin-replacement-v1')
        declaration = copy.deepcopy(model['behaviors']['world.company-admin-replacement']); declaration['script'] = 'scripts/flow.lua'
        if name == 'signature': declaration['exports']['replace']['arguments'] = ['string']
        if name == 'schema': declaration['state_schema'] = 1
        manifest['behaviors'] = {'replacement': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.company-admin-replacement': 'replacement'}
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)
    creator = '''return {create=function(kind)
host.world();assert(kind=='person')
local id=host.person('Replacement Lua',44,'10.20.30.40','10.20.30.40','10.20.30.40',1,2,true)
host.person_status(id,0);host.capture_naming_pools('Lua','','');host.random(7,7)
return id end}'''
    for name, source, target, feature in [
        ('nested-custom', creator, 'world.person-factory', 'person-factory-v1'),
        ('nested-error', creator.replace('return id', 'error("replacement-private-marker")'), 'world.person-factory', 'person-factory-v1'),
        ('record-error', 'return {generate=function(n,id,i) error("replacement-private-marker") end}', 'records.financial', 'financial-record-v1'),
    ]:
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}; manifest['requires'].append(feature)
        declaration = copy.deepcopy(model['behaviors'][target]); declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'nested': declaration}; manifest['replacements'] = {'org.hackerelite.base:' + target: 'nested'}
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite administrator replacement ') as directory:
        root = Path(directory); fixtures(root, base)
        vectors = [dict(seed=seed, actor=actor, status=status, mailbox=mailbox, other_status=other)
                   for seed in [1, 12345, 0xffffffff] for actor in NAMES for status in [0, 1, -4, -0x80000000, 0x7fffffff]
                   for mailbox in [False, True] for other in [0, -4]]
        repairs = [dict(seed=seed, mailbox=mailbox, other_status=other, mailbox_status=mail_status)
                   for seed in [1, 12345, 0xffffffff] for mailbox in [False, True] for other in [0, -4] for mail_status in [0, -4]]
        write_json(root / 'vectors.json', vectors); write_json(root / 'repair-vectors.json', repairs)
        for suffix in [[], ['restart']]:
            before = {str(p): (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'saved').rglob('*') if p.is_file()}
            result = subprocess.run([str(binary), str(data), str(base), str(root), *suffix], capture_output=True, text=True, timeout=150)
            assert 'replacement-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='', flush=True); assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {str(p): (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'saved').rglob('*') if p.is_file()}, 'Repair wrote saved files'
            else:
                for filename, rows, repairing in [('actual.json', vectors, False), ('repairs.json', repairs, True)]:
                    actual = json.loads((root / filename).read_text()); assert len(actual) == len(rows)
                    for v, got in zip(rows, actual): assert got == reference(**v, repair=repairing), f'{v}\nactual={got}\nexpected={reference(**v, repair=repairing)}'
                born = birth(12345, False); state = born['after']
                for _ in range(2): state ^= state >> 13; state ^= (state << 21) & 0xffffffff; state ^= state >> 11
                expected = names('Saved owner é')
                for i in [0, 2, 4]: expected[i] = born['name']
                expected = [[company, name] for company, name in zip(COMPANIES, expected)] + [[born['name'], 'Unlisted']]
                assert json.loads((root / 'fallback.json').read_text()) == {'name': born['name'], 'observation': dict(after=state, administrators=expected)}
                print('180 status and 24 repair vectors plus direct factory fallback matched', flush=True)
