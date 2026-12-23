# SPDX-License-Identifier: GPL-3.0-or-later
"""Deferred rewards compose selected money, fines, completion and saved state."""
from pathlib import Path
import copy
import itertools
import json
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fixtures.mission_reward_balance import expected


def check(binary, data, base, root, cases, variant, replacement=None):
    directory = root / ('run-' + variant)
    directory.mkdir()
    write_json(directory / 'cases.json', cases)
    command = [str(binary), str(data), str(base), str(directory)]
    if replacement:
        command.append(str(replacement))
    result = subprocess.run(command, capture_output=True, text=True, timeout=150)
    assert result.returncode == 0, result.stderr
    assert 'reward-private-marker' not in result.stdout + result.stderr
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
        assert after['random_state'] == want['seed'], (variant, case)
        assert actual.get('hooks', []) == want['hooks']
        assert actual.get('stale', False) == case.get('stale', False)
        assert after['mail']['pending'] == []
        retained = before['missions'][want['completed']:]
        assert after['missions'][:len(retained)] == retained
        fines = after['missions'][len(retained):]
        assert len(fines) == len(want['fines'])
        for index, (mission, oracle) in enumerate(zip(fines, want['fines'])):
            fine = mission['fine']
            assert (fine['destination']['bank'], fine['destination']['number'], fine['amount'], fine['due_date'], fine['payer']) == (
                oracle['bank'], oracle['account'], oracle['amount'], oracle['due'], oracle['payer']), (variant, case, fine, oracle)
            assert mission['id'] == before['mission_board']['next_mission_id']+index
        assert after['mission_board']['next_mission_id'] == before['mission_board']['next_mission_id']+len(fines)


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    model = json.loads((base / 'manifest.json').read_text())
    original = behavior_script(base, 'world.mail').read_text()
    with tempfile.TemporaryDirectory(prefix='hacker elite rewards ') as temporary:
        root = Path(temporary)
        cases = [dict(balance=balance, payment=payment, status=status) for balance, payment, status in
            itertools.product([-2**31, -1, 0, 2**31-1], [-2**31, -101, 0, 101, 2**31-1], [0,1,2])]
        cases += [dict(logs=4095), dict(logs=4096), dict(logs=4096, status=2), dict(full=True),
            dict(full=True, payment=0), dict(save_before=True), dict(reload=True), dict(stale=True)]
        check(binary, data, base, root, cases, 'default')

        def pack(name, rules):
            folder = root/name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['behaviors'], manifest['replacements'] = {}, {}
            for index, (target, feature, source) in enumerate(rules):
                key = 'rule' + str(index)
                declaration = copy.deepcopy(model['behaviors'][target])
                declaration['script'] = 'scripts/' + key + '.lua'
                manifest['requires'].append(feature)
                manifest['behaviors'][key] = declaration
                manifest['replacements']['org.hackerelite.base:' + target] = key
                (folder / declaration['script']).write_text(source)
            write_json(folder / 'manifest.json', manifest)
            return folder

        for name, source in {
            'suppress': 'return {changed=function() return nil end}',
            'forced': 'return {changed=function() host.fine(17,host.date()+60,"org.hackerelite.base:bank.overdraft.offence"); return nil end}',
        }.items():
            selected = pack(name, [('player.balance-change', 'player-balance-change-v1', source)])
            check(binary, data, base, root, [{}, dict(payment=0), dict(payment=101), dict(status=2)], name, selected)
        assignment = 'return {assign=function() error("reward-private-marker") end}'
        selected = pack('assignment-error', [('missions.fine-assignment', 'fine-assignment-v1', assignment)])
        check(binary, data, base, root, [{}, dict(payment=0)], 'assignment-error', selected)
        late = original.replace('  host.complete(index)\n  return true',
            '  host.complete(index)\n  error("reward-private-marker")\n  return true')
        assert late != original
        selected = pack('late', [('world.mail', 'world-mail-v12', late)])
        check(binary, data, base, root, [{}], 'late', selected)
        coupled = original.replace('  local difficulty = host.mission(index, "difficulty")',
            '  assert(host.balance()==899)\n  host.pay(-1000,prefix .. "payment.description")\n'
            '  assert(host.balance()==899)\n  local difficulty = host.mission(index, "difficulty")')
        advance = 'return {assign=function() host.pay(1000,"org.hackerelite.base:mail.payment.description"); return nil end}'
        selected = pack('coupled', [('world.mail', 'world-mail-v12', coupled),
            ('missions.fine-assignment', 'fine-assignment-v1', advance)])
        check(binary, data, base, root, [dict(reload=True)], 'coupled', selected)
        start = original.index('  process = function(event)')
        ordered = original[:start] + '''  process=function(event)
    assert(event=="recipient")
    host.pay(-1,prefix .. "payment.description"); host.complete(0)
    host.pay(-1,prefix .. "payment.description"); host.complete(0)
    return "processed"
  end,
}
'''
        selected = pack('order', [('world.mail', 'world-mail-v12', ordered)])
        check(binary, data, base, root, [dict(order=True)], 'order', selected)
        print('Reward arithmetic, selected consequences, completion order, rollback and saved continuation passed')
