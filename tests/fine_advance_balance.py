# SPDX-License-Identifier: GPL-3.0-or-later
"""Fine advances use selected current-account consequences before returning."""
import copy
import itertools
from pathlib import Path
import json
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from fine_assignment import invoke
from fixtures.fine_advance_balance import expected


def verify(case, value, payment, status, policy='default', override=None):
    before, actual = value['before'], value['actual']
    want = expected(case, before, payment, status, policy, override)
    if want.get('error'):
        assert actual.get('error'), (case, actual)
        return
    assert not actual.get('error'), (case, actual)
    after = actual['after']
    assert after['account']['balance'] == want['balance'], (case, after['account'], want)
    assert after['random_state'] == want['seed']
    logs = after['account']['logs']
    assert len(logs) == want['logs']
    assert logs[:len(before['account']['logs'])] == before['account']['logs']
    for log in logs[len(before['account']['logs']):]:
        assert (log['date'], log['source'], log['owner'], log['type'], log['suspicious']) == (
            before['date'], 'unknown', 'Agent', 1, 0)
        assert log['description']['behavior'] == 'org.hackerelite.base:missions.fine-assignment'
        assert log['description']['key'] == 'org.hackerelite.base:mail.payment.description'
    count = len(before['missions'])
    assert after['missions'][:count] == before['missions']
    assert len(after['missions']) == count + len(want['fines'])
    assert after['mission_board']['offers'] == before['mission_board']['offers']
    assert after['mission_board']['next_mission_id'] == before['mission_board']['next_mission_id'] + len(want['fines'])
    for index, (mission, (oracle, pay, paid)) in enumerate(zip(after['missions'][count:], want['fines'], strict=True)):
        fine = mission['fine']
        assert (fine['destination']['bank'], fine['destination']['number'], fine['amount'], fine['due_date'], fine['payer']) == (
            oracle['bank'], oracle['account'], oracle['amount'], oracle['due'], oracle['payer'])
        assert mission['id'] == before['mission_board']['next_mission_id'] + index
        assert (mission['payment'], mission['payment_status']) == (pay, paid)
        assert not mission['links'] and not mission.get('codes')


if __name__ == '__main__':
    binary, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    model = json.loads((base/'manifest.json').read_text())
    factory = behavior_script(base, 'missions.fine').read_text()
    assignment = behavior_script(base, 'missions.fine-assignment').read_text()
    marker = '.. ".net", 0, -1, 0,'
    assert marker in factory
    with tempfile.TemporaryDirectory(prefix='he fine advance ') as directory:
        root = Path(directory)

        def pack(name, payment=-101, status=2, balance=None, assign=None):
            folder = root/name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['behaviors'], manifest['replacements'] = {}, {}
            source = factory.replace(marker, f'.. ".net", amount==37 and {payment} or 0, amount==37 and {status} or -1, 0,')
            rules = [('missions.fine', 'fine-mission-v2', source)]
            if balance is not None:
                rules.append(('player.balance-change', 'player-balance-change-v1', balance))
            if assign is not None:
                rules.append(('missions.fine-assignment', 'fine-assignment-v1', assign))
            for index, (target, feature, source) in enumerate(rules):
                key = 'rule'+str(index)
                declaration = copy.deepcopy(model['behaviors'][target])
                declaration['script'] = 'scripts/'+key+'.lua'
                manifest['requires'].append(feature)
                manifest['behaviors'][key] = declaration
                manifest['replacements']['org.hackerelite.base:'+target] = key
                (folder/declaration['script']).write_text(source)
            write_json(folder/'manifest.json', manifest)
            return folder

        total = 0
        for index, (payment, status) in enumerate(itertools.product([-2**31, -101, 0, 101, 2**31-1], [-1, 0, 1, 2])):
            selected = pack('terms'+str(index), payment, status)
            cases = [dict(direct=True, amount=37, balance=b) for b in [-2**31, -1, 0, 2**31-1]]
            for case, value in zip(cases, invoke(binary, data, base, root, cases, selected), strict=True):
                verify(case, value, payment, status)
            total += len(cases)
        selected = pack('bounds')
        cases = [dict(direct=True, amount=37, balance=0, **flags) for flags in [
            dict(missions=254), dict(missions=255), dict(missions=256), dict(logs=4095), dict(logs=4096),
            dict(last_id=True), dict(exhausted=True), dict(cancelled=True)]]
        for case, value in zip(cases, invoke(binary, data, base, root, cases, selected), strict=True):
            if case.get('cancelled'):
                assert value['actual'].get('failure') == 4
            else:
                verify(case, value, -101, 2)
        total += len(cases)
        policies = {
            'decline': 'return {changed=function() return nil end}',
            'force': 'return {changed=function() host.fine(17,host.date()+60,"org.hackerelite.base:bank.overdraft.offence");return nil end}',
            'once': 'return {changed=function(_,balance) if balance==-1 then host.fine(17,host.date()+60,"org.hackerelite.base:bank.overdraft.offence") end;return nil end}',
        }
        for name in ['decline', 'force']:
            selected = pack(name, balance=policies[name])
            cases = [dict(direct=True, amount=37, balance=b) for b in [0, 3000]]
            for case, value in zip(cases, invoke(binary, data, base, root, cases, selected), strict=True):
                verify(case, value, -101, 2, name)
            total += len(cases)
        pay = 'return {assign=function() host.pay(-1,"org.hackerelite.base:mail.payment.description");return nil end}'
        case = dict(direct=True, amount=37, balance=0)
        selected = pack('two-advances', balance=policies['once'], assign=pay)
        verify(case, invoke(binary, data, base, root, [case], selected)[0], -101, 2, 'once', -1)
        selected = pack('capacity-chain', assign=pay)
        assert invoke(binary, data, base, root, [case], selected)[0]['actual'].get('error')
        total += 2
        late = assignment.replace('    return nil', '    if status==2 then error("fine-assignment-private") end\n    return nil')
        for name, assign, balance, failure in [
            ('late', late, None, 0),
            ('balance-instructions', None, 'return {changed=function() while true do end end}', 1),
            ('balance-host-calls', None, 'return {changed=function() while true do host.date() end end}', 3),
            ('nested-assignment', 'return {assign=function(payment) if payment==0 then while true do end end; host.pay(payment,"org.hackerelite.base:mail.payment.description");return nil end}',
                policies['force'], 1),
        ]:
            selected = pack(name, assign=assign, balance=balance)
            actual = invoke(binary, data, base, root, [case], selected)[0]['actual']
            assert actual.get('error') and actual.get('failure') == failure, (name, actual)
            total += 1
        print(f'{total} fine advance cases: native arithmetic/order, selected children, bounded chains, rollback and saved continuation passed')
