# SPDX-License-Identifier: GPL-3.0-or-later
"""Central-mainframe creation, native numeric/order vectors and selected replacements."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fixtures.central_mainframe import expected
from fixtures.internal_services import ConstructorRandom


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = behavior_script(base, 'world.central-mainframe').read_text()
    computer = 'host.computer("77.8.9.10",company .. " Central Mainframe",company,"org.hackerelite.base:world.computer.mainframe","org.hackerelite.base:world.company.name",10,20,false,1,true,4,5,9,80,true,false);'
    complete = computer + 'host.bank("77.8.9.10",3);host.challenges("77.8.9.10");'
    custom = complete + '''host.cypher("77.8.9.10",77);host.challenge("77.8.9.10","cypher",2)
        host.challenge("77.8.9.10","password",4)
        assert(host.file("77.8.9.10","custom",2,3,4,2,2.5,9))
        host.log("77.8.9.10",host.world_date(),"custom-source"," ",0,1,"org.example.mainframe:background")
        host.account("77.8.9.10","admin","custom-word",1);return "77.8.9.10"'''
    bodies = {
        'custom': custom,
        'empty': complete + 'return "77.8.9.10"',
        'error': 'error("internal-factory-private")',
        'late': custom.replace('return "77.8.9.10"', 'error("internal-factory-private")'),
        'existing': 'return "10.20.30.41"',
        'existing-write': 'host.challenges("10.20.30.41");return "10.20.30.41"',
        'no-bank': computer + 'host.challenges("77.8.9.10");return "77.8.9.10"',
        'no-parent': computer + 'host.bank("77.8.9.10",3);return "77.8.9.10"',
        'parent-twice': complete + 'host.challenges("77.8.9.10");return "77.8.9.10"',
        'parent-missing': computer + 'host.challenge("77.8.9.10","password",10);return "77.8.9.10"',
        'challenge-twice': complete + 'host.challenge("77.8.9.10","password",10);host.challenge("77.8.9.10","password",10);return "77.8.9.10"',
        'challenge-unknown': complete + 'host.challenge("77.8.9.10","face",10);return "77.8.9.10"',
        'challenge-negative': complete + 'host.challenge("77.8.9.10","password",-1);return "77.8.9.10"',
        'cypher-unknown': complete + 'host.challenge("77.8.9.10","cypher",10);return "77.8.9.10"',
        'cypher-twice': complete + 'host.cypher("77.8.9.10",0);host.cypher("77.8.9.10",1);return "77.8.9.10"',
        'double': complete + complete.replace('77.8.9.10', '77.8.9.11') + 'return "77.8.9.10"',
        'wrong-kind': complete.replace(',4,5,9,80,', ',2,5,9,80,') + 'return "77.8.9.10"',
        'wrong-owner': complete.replace(',company,"org.hackerelite', ',"Other Company","org.hackerelite') + 'return "77.8.9.10"',
        'resource': 'return host.resource("../data/wordlist.txt")',
        'world': 'host.world();return "10.20.30.41"',
        'budget': 'while true do end',
        'heap': 'return string.rep("x",9000000)',
        'module': 'return "10.20.30.41"',
        'feature': 'return "10.20.30.41"',
        'signature': 'return "10.20.30.41"',
    }
    for name in [*bodies, 'words']:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['id'] = 'org.example.mainframe'
        manifest['requires'] += ['messageformat-v1', 'computer-revelation-v1'] + ([] if name == 'feature' else ['central-mainframe-v1'])
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.central-mainframe'])
        declaration['script'] = 'scripts/create.lua'
        if name == 'signature':
            declaration['exports']['create']['arguments'] = ['boolean']
        manifest['behaviors'] = {'factory': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.central-mainframe': 'factory'}
        write_json(folder / 'manifest.json', manifest)
        write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {'background': 'Custom mainframe log'}})
        source = default.replace('data/wordlist.txt', 'data/custom-words.txt') if name == 'words' else 'return {central_mainframe=function(company) ' + bodies[name] + ' end}'
        if name == 'module':
            source = 'host.challenges("10.20.30.41");' + source
        (folder / 'scripts/create.lua').write_text(source)
    return bodies


def verify(case, value):
    before, actual = value['before'], value['actual']
    if case.get('reject') or case.get('provider') not in [None, 'words', 'custom', 'empty']:
        assert actual.get('error'), (case, actual)
        if case.get('cancelled') or case.get('cancel_mask'):
            assert actual.get('failure') == 4, (case, actual)
        if case.get('provider') == 'budget':
            assert actual.get('failure') == 1
        return
    assert not actual.get('error'), (case, actual)
    after = actual['after']
    host, computer = after['hosts'][-1], after['company_world']['computers'][-1]
    assert actual['address'] == host['address'] == computer['address']
    assert computer['security']['type'] == 4
    assert 'layout' not in computer
    if case.get('provider') in ['custom', 'empty']:
        assert after['random_state'] == before['random_state'] and actual['masks'] == actual['reads'] == 0
        assert host['address'] == '77.8.9.10'
        if case['provider'] == 'empty':
            assert computer['high_security'] == []
        else:
            assert computer['high_security'] == [dict(kind='cypher', security=2), dict(kind='password', security=4)]
            assert computer['cypher_difficulty'] == 77
            assert computer['logs'][0]['visible']['data'] == ['Custom mainframe log', None, None]
            assert computer['records']['entries'][0]['fields']['Password'] == 'custom-word'
        return
    want = expected(case, before)
    assert after['random_state'] == want['seed'], (case, after['random_state'], want['seed'])
    assert actual['masks'] == actual['reads'] == 1
    company = case.get('company', 'Fixture Company')
    assert computer['name'] == company + ' Central Mainframe' and computer['company'] == company
    assert (host['address'], host['x'], host['y']) == (want['address'], want['x'], want['y'])
    assert (host['listed'], host['display'], host['targetable']) == (False, 1, company != 'Government')
    assert not computer['externally_open'] and computer['running'] and computer['revelation_version'] == 0.0
    security = computer['security']
    assert [security['type'], security['speed'], security['action'], computer['login_difficulty']] == [4, want['speed'], 9, want['difficulty']]
    assert [[s['type'], s['level']] for s in security['systems']] == want['systems'] and all(s['enabled'] and 'bypassed' not in s for s in security['systems'])
    assert computer['high_security'] == [dict(kind='password', security=10), dict(kind='voice', security=10)]
    assert computer['cypher_difficulty'] is None
    bank = host['files']
    assert len(bank['memory']) == want['capacity'] and bank['memory'] == want['memory']
    assert not bank['formatted'] and bank['next_id'] == len(want['files']) + 1
    files = [dict(id=f['id'], **{('software' if k == 'software_type' else k): v for k, v in f['data'].items()}) for f in bank['entries']]
    assert files == want['files'], (case, files, want['files'])
    assert len(computer['logs']) == len(want['logs'])
    for pair, source in zip(computer['logs'], want['logs'], strict=True):
        assert pair['visible'] == pair['original'] == dict(date=before['date'], source=source, owner=' ', type=1, suspicious=0, data=['Accessed File', None, None])
    assert computer['records']['entries'][0]['fields'] == dict(Name='admin', Password=want['password'], Security='1')


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he central mainframe é ') as directory:
        root = Path(directory)
        bodies = fixtures(root, base)
        cases = [dict(seed=seed, size=size) for seed in [1, 17, 12345, 2**32 - 1] for size in [0, 1, 2, 5, 8, 9, 10, 11, 12, 25, 2**31 - 1]]
        cases += [dict(seed=seed, alternating=True) for seed in [7, 11, 24, 500]]
        cases += [dict(company=name) for name in ['Government', 'A', 'AB', 'éA', '€x', 'A' * 45]]
        random = ConstructorRandom(12345)
        cases.append(dict(seed=12345, occupied=[[random.scaled(593), random.scaled(314)] for _ in range(33)]))
        cases += [dict(reject=True, **{flag: True}) for flag in ['duplicate', 'full', 'cancelled', 'cancel_mask', 'missing_mask', 'bad_mask', 'throw_mask', 'water', 'missing_words', 'empty_words', 'unknown_company']]
        cases += [dict(reject=True, company=name) for name in ['A' * 46, 'é€']]
        cases += [dict(provider=name, missing_mask=name in ['custom', 'empty']) for name in [*bodies, 'words']]
        cases[0]['save'] = True
        write_json(root / 'cases.json', cases)
        result = subprocess.run([str(binary), str(data), str(base), str(root), '--mainframe'], text=True, capture_output=True, timeout=240)
        assert result.returncode == 0, result.stderr
        assert not result.stderr, result.stderr
        observed = json.loads((root / 'observed.json').read_text())
        for case, value in zip(cases, observed, strict=True):
            verify(case, value)
        restored = subprocess.run([str(binary), str(data), str(base), str(root), '--mainframe-inspect'], text=True, capture_output=True, timeout=30)
        assert restored.returncode == 0, restored.stderr
        assert json.loads((root / 'restored.json').read_text()) == observed[0]['actual']['after']
        print(f'{len(cases)} central-mainframe constructors, native RNG/files/logs/passwords, selected requirements, rollback and saved inspection passed')
