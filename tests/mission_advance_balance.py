# SPDX-License-Identifier: GPL-3.0-or-later
"""Automatic/Contact advances, selected consequences and atomic publication."""
from pathlib import Path
import copy
import itertools
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from fixtures.mission_advance_balance import expected


def check(binary, data, base, root, cases, variant, replacement=None):
    directory = root / ('run-' + variant)
    directory.mkdir()
    write_json(directory / 'cases.json', cases)
    command = [str(binary), str(data), str(base), str(directory)]
    if replacement:
        command.append(str(replacement))
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert result.returncode == 0, result.stderr
    assert 'advance-private-marker' not in result.stdout + result.stderr
    observed = json.loads((directory / 'observed.json').read_text())
    assert len(observed) == len(cases)
    for case, value in zip(cases, observed):
        before, actual = value['before'], value['actual']
        want = expected(case, before, variant)
        if want.get('error'):
            assert actual.get('error'), (variant, case, actual)
            continue
        assert not actual.get('error'), (variant, case, actual)
        after = actual['after']
        assert after['account']['balance'] == want['balance'], (variant, case, after['account'])
        assert len(after['account']['logs']) == want['logs'], (variant, case)
        assigned = before['mission_board']['offers'][0]['mission']
        assert after['missions'][:len(before['missions'])] == before['missions']
        assert after['missions'][len(before['missions'])] == assigned
        assert after['mission_board']['offers'] == before['mission_board']['offers'][1:]
        assert len(after['missions']) == len(before['missions']) + 1 + want['fined']
        assert actual.get('stale', False) == case.get('stale', False)
        if want['logs'] > case.get('logs', 0):
            log = after['account']['logs'][-1]
            producer = 'org.hackerelite.base:missions.' + ('contact' if case['flow'] == 'contact' else 'board')
            assert log['description']['behavior'] == producer
            assert (log['date'], log['source'], log['owner'], log['type'], log['suspicious']) == (
                before['date'], 'unknown', 'Agent', 1, 0)
        if not want['fined']:
            assert after['random_state'] == before['random_state']
            assert after['mission_board']['next_mission_id'] == before['mission_board']['next_mission_id']
            continue
        fine, oracle = after['missions'][-1], want['fine']
        objective = fine['fine']
        assert (objective['destination']['bank'], objective['destination']['number'], objective['amount'],
                objective['due_date'], objective['payer']) == (
            oracle['bank'], oracle['account'], oracle['amount'], oracle['due'], oracle['payer']), (variant, case, objective, oracle)
        assert after['random_state'] == oracle['seed']
        assert fine['id'] == before['mission_board']['next_mission_id']
        assert after['mission_board']['next_mission_id'] == fine['id'] + 1


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    model = json.loads((base / 'manifest.json').read_text())
    with tempfile.TemporaryDirectory(prefix='hacker elite advances ') as temporary:
        root = Path(temporary)
        vectors = [dict(balance=balance, payment=payment, status=status)
            for balance, payment, status in itertools.product([-2**31, -1, 0, 2**31-1], [-101, 0, 101], [0, 1, 2])]
        vectors += [dict(logs=4095), dict(logs=4096), dict(logs=4096, status=0), dict(full=True),
            dict(full=True, payment=0), dict(save_before=True), dict(reload=True), dict(stale=True)]
        vectors += [dict(payment=payment, status=status) for payment, status in
            itertools.product([-2**31, 2**31-1], [1, 2])]
        both = lambda values: [dict(value, flow=flow) for flow in ['automatic', 'contact'] for value in values]
        check(binary, data, base, root, both(vectors), 'default')
        sources = {
            'suppress': 'return {changed=function() return nil end}',
            'forced': 'local calls=0; return {changed=function() calls=calls+1; host.fine(17*calls,host.date()+60,"org.hackerelite.base:bank.overdraft.offence"); return nil end}',
            'late': 'return {changed=function() host.fine(500,host.date()+60,"org.hackerelite.base:bank.overdraft.offence"); error("advance-private-marker") end}',
            'assignment-error': 'return {assign=function() error("advance-private-marker") end}',
        }
        for name, source in sources.items():
            folder = root / name
            manifest = gameplay_pack(folder)
            target = 'missions.fine-assignment' if name == 'assignment-error' else 'player.balance-change'
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['requires'].append('fine-assignment-v1' if name == 'assignment-error' else 'player-balance-change-v1')
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'rule': declaration}
            manifest['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/flow.lua').write_text(source)
            cases = [dict(payment=payment, status=status) for payment, status in [(-101,2), (0,1), (101,2), (101,0)]]
            check(binary, data, base, root, both(cases), name, folder)
        print('Automatic/Contact advances preserve wrapping arithmetic, selected fine draws, grants and saved publication')
