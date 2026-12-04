# SPDX-License-Identifier: GPL-3.0-or-later
"""Administrator selection against independent insertion trees and factory draws."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from person_factory import reference as birth

COMPANIES = ['Fixture Company', 'KCompany', 'ACompany', 'ZCompany', 'Government', 'Uplink', 'Player', 'ExistingCorp']
KNOWN = {'KCompany': '', 'ExistingCorp': 'Unresolved captured name'}
DIRECTORS = {'ExistingCorp': 'Captured director'}
EXCLUDED = {'Government', 'Uplink', 'Player'}


def preorder(names):
    root = None
    for name in names:
        node = [name, None, None]
        if root is None: root = node
        else:
            at = root
            while True:
                side = 1 if name < at[0] else 2
                if at[side] is None: at[side] = node; break
                at = at[side]
    def visit(node):
        return [] if node is None else [node[0], *visit(node[1]), *visit(node[2])]
    return visit(root)


def reference(seed, mailbox, ada, other_status, director=False):
    state = seed
    actors = ['internal@Fixture Company.net', 'Saved owner é', 'PLAYER', 'Other owner', 'Zed', 'Ada']
    statuses = {'Saved owner é': 0, 'Other owner': other_status, 'Zed': 0, 'Ada': 0, 'internal@Fixture Company.net': 0}
    targetable = {'Saved owner é', 'Other owner', 'Zed'} | ({'Ada'} if ada else set())
    if mailbox: targetable.add('internal@Fixture Company.net')
    eligible = [name for name in preorder(actors) if name in targetable and statuses[name] == 0]
    def draw(count):
        nonlocal state
        state ^= state >> 13
        state ^= (state << 21) & 0xffffffff
        state ^= state >> 11
        return ((state * 0xDEADBF03) & 0x7fffffff) * count // (1 << 31)
    result = dict(KNOWN)
    directors = dict(DIRECTORS)
    if director: directors[COMPANIES[0]] = "Retained director"
    for company in preorder(COMPANIES):
        if company in KNOWN: continue
        if company in EXCLUDED:
            result[company] = 'Unlisted'
            directors.setdefault(company, 'Unlisted')
        else:
            if company not in directors: directors[company] = eligible[draw(len(eligible))]
            result[company] = eligible[draw(len(eligible))]
    return dict(after=state, administrators=[[name, result[name]] for name in COMPANIES],
                directors=[[name, directors.get(name)] for name in COMPANIES])


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    custom = '''return {initialize=function()
for i=0,host.company_count()-1 do
 if not host.administrator_known(i) then
  if not host.managing_director_known(i) then host.capture_managing_director(i,'Lua director '..tostring(i)) end
  host.capture_administrator(i,'Lua unresolved '..tostring(i))
 end
end
return nil end}'''
    variants = {
        'custom': custom,
        'module-error': 'error("administrator-private-marker")',
        'module-host': 'host.company_count();' + custom,
        'missing': 'return {initialize=function() return nil end}',
        'double': custom.replace('for i=0,', "host.capture_administrator(0,'first');host.capture_administrator(0,'second');for i=0,"),
        'known': custom.replace('for i=0,', "host.capture_administrator(1,'changed');for i=0,"),
        'outside': custom.replace('for i=0,', 'host.capture_administrator(999,"bad");for i=0,'),
        'negative': custom.replace('for i=0,', 'host.company_name(-1);for i=0,'),
        'large': custom.replace("'Lua unresolved '..tostring(i)", 'string.rep("x",128)'),
        'nul': custom.replace("'Lua unresolved '..tostring(i)", 'string.char(0)'),
        'utf8': custom.replace("'Lua unresolved '..tostring(i)", 'string.char(255)'),
        'status-index': custom.replace('for i=0,', 'host.person_name(513);for i=0,'),
        'status-unknown': custom.replace('for i=0,', 'host.person_status(0);for i=0,'),
        'late-error': custom.replace('return nil', 'host.random(1,1);error("administrator-private-marker")'),
        'budget': custom.replace('return nil', 'while true do end'),
    }
    variants['missing-director'] = custom.replace("if not host.managing_director_known(i) then host.capture_managing_director(i,'Lua director '..tostring(i)) end", '')
    for name, call in {
        'director-double': "host.capture_managing_director(0,'first');host.capture_managing_director(0,'second')",
        'director-known': "host.capture_managing_director(7,'changed')",
        'director-outside': "host.capture_managing_director(999,'bad')",
        'director-large': "host.capture_managing_director(0,string.rep('x',128))",
        'director-nul': "host.capture_managing_director(0,string.char(0))",
        'director-utf8': "host.capture_managing_director(0,string.char(255))",
    }.items():
        variants[name] = custom.replace('for i=0,', call+';for i=0,')
    for name in ['feature', 'signature', 'schema']: variants[name] = custom
    for name, source in variants.items():
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        if name != 'feature': manifest['requires'].append('company-administrators-v2')
        declaration = copy.deepcopy(model['behaviors']['world.company-administrators']); declaration['script'] = 'scripts/flow.lua'
        if name == 'signature': declaration['exports']['initialize']['arguments'] = ['integer']
        if name == 'schema': declaration['state_schema'] = 1
        manifest['behaviors'] = {'administrators': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.company-administrators': 'administrators'}
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)
    factory = '''return {create=function(kind)
host.world();assert(kind=='person')
local id=host.person('Fallback Lua',44,'10.20.30.40','10.20.30.40','10.20.30.40',1,2,true)
host.person_status(id,0);host.capture_naming_pools('Lua','','');host.random(7,7)
return id end}'''
    for name, source, target, feature in [
        ('nested-custom', factory, 'world.person-factory', 'person-factory-v1'),
        ('nested-error', factory.replace('return id', 'error("administrator-private-marker")'), 'world.person-factory', 'person-factory-v1'),
        ('nested-unknown-company', factory.replace('host.world();', "host.world();host.company('Unknown company','','',0,0,0,0,false);"), 'world.person-factory', 'person-factory-v1'),
        ('record-error', 'return {generate=function(n,id,i) error("administrator-private-marker") end}', 'records.financial', 'financial-record-v1'),
    ]:
        folder = root / name; manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}; manifest['requires'].append(feature)
        declaration = copy.deepcopy(model['behaviors'][target]); declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'nested': declaration}; manifest['replacements'] = {'org.hackerelite.base:' + target: 'nested'}
        write_json(folder / 'manifest.json', manifest); (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite administrators ') as directory:
        root = Path(directory); fixtures(root, base)
        vectors = [dict(seed=seed, mailbox=mailbox, ada=ada, other_status=status, director=director)
                   for seed in [1, 12345, 0xffffffff] for mailbox in [False, True] for ada in [False, True] for status in [0, -4] for director in [False, True]]
        write_json(root / 'vectors.json', vectors)
        for suffix in [[], ['restart']]:
            before = {str(p): (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'saved').rglob('*') if p.is_file()}
            result = subprocess.run([str(binary), str(data), str(base), str(root), *suffix], capture_output=True, text=True, timeout=150)
            assert 'administrator-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='', flush=True); assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {str(p): (p.read_bytes(), p.stat().st_mtime_ns) for p in (root / 'saved').rglob('*') if p.is_file()}, 'Restore wrote saves'
            else:
                actual = json.loads((root / 'actual.json').read_text())
                assert len(actual) == len(vectors)
                for v, got in zip(vectors, actual): assert got == reference(**v), f'{v}\nactual={got}\nexpected={reference(**v)}'
                born = birth(12345, False); state = born['after']
                for _ in range(5):
                    state ^= state >> 13; state ^= (state << 21) & 0xffffffff; state ^= state >> 11
                fallback = json.loads((root / 'fallback.json').read_text())
                expected = [[name, KNOWN.get(name, 'Unlisted' if name in EXCLUDED else born['name'])] for name in COMPANIES]
                expected.append([born['name'], 'Unlisted'])
                directors = [[name, DIRECTORS.get(name, None if name in KNOWN else 'Unlisted' if name in EXCLUDED else born['name'])] for name in COMPANIES]
                directors.append([born['name'], 'Unlisted'])
                assert fallback == {'name': born['name'], 'observation': {'after': state, 'administrators': expected, 'directors': directors}}, fallback
                print('96 independent leadership/preorder/RNG vectors and direct factory fallback matched', flush=True)
