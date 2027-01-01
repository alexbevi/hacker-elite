# SPDX-License-Identifier: GPL-3.0-or-later
"""Check the selected daily phase through live world preparation/publication."""
import copy
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

binary, data, base = map(lambda value: Path(value).resolve(), sys.argv[1:4])
model = json.loads((base / 'manifest.json').read_text())
expiry = behavior_script(base, 'missions.fine-expiry').read_text()
failure = behavior_script(base, 'missions.fine-failure').read_text()


def invoke(root, name, cases, replacements=None, *, effects=False, rules=None, followup=False, registered=False,
           stable_indices=True, scenario=None):
    home = root / name; home.mkdir(); write_json(home / 'cases.json', cases)
    command = [str(binary), str(data), str(base), str(home)]
    if followup:
        scenario = 'fine_registered_expiry.lua' if registered else 'fine_followup.lua'
    if scenario:
        shutil.copyfile(Path(__file__).parent / 'lua/scenarios' / scenario, home / 'scenario.lua')
    if replacements:
        pack = home / 'pack'; manifest = gameplay_pack(pack)
        manifest['id'] = 'org.example.fine-dispatch'; manifest['dependencies'] = {'hacker-elite': model['version']}
        manifest['requires'] += ['fine-expiry-v2', 'fine-failure-v1', 'fine-payment-v1']
        if stable_indices:
            manifest['requires'].append('fine-expiry-indices-v1')
        if 'missions.fine-expiry-legacy-flow' in replacements:
            manifest['requires'].append('legacy-fine-expiry-flow-v1')
        if effects:
            manifest['requires'].append('fine-expiry-effects-v1')
        legacy_followup = 'missions.fine-followup-compatibility' in replacements
        if legacy_followup:
            manifest['requires'].append('fine-followup-rule-selector-v1')
        if 'missions.fine-expiry-compatibility' in replacements:
            manifest['requires'].append('fine-expiry-rule-selector-v1')
        elif rules or (followup and not legacy_followup):
            manifest['requires'] += ['pack-fine-expiry-effects-v1', 'pack-event-cadence-v1']
        if registered:
            manifest['requires'].append('pack-fine-expiry-effects-v2')
        if followup:
            manifest['requires'].append('messageformat-v1')
            if not legacy_followup:
                manifest['requires'].append('pack-fine-followup-rule-v1')
            fixture = Path(__file__).parent / 'fixtures/fine-followup'
            declaration = copy.deepcopy(model['behaviors']['missions.fine-failure'])
            declaration['script'] = 'scripts/alternate-fine-followup.lua'
            shutil.copyfile(fixture / 'rule.lua', pack / declaration['script'])
            shutil.copyfile(fixture / 'en.json', pack / 'locales/en.json')
        manifest['behaviors'] = {}; manifest['replacements'] = {}
        if followup:
            manifest['behaviors']['missions.alternate-followup'] = declaration
        for key, script in (rules or {}).items():
            declaration = copy.deepcopy(model['behaviors']['missions.fine-expiry'])
            declaration['script'] = 'scripts/' + key + '.lua'
            manifest['behaviors'][key] = declaration
            (pack / declaration['script']).write_text(script)
        for behavior, script in replacements.items():
            declaration = copy.deepcopy(model['behaviors'][behavior])
            declaration.pop('imports', None)
            declaration.pop('event_effect', None)
            declaration['script'] = 'scripts/' + behavior + '.lua'
            manifest['behaviors'][behavior] = declaration
            if registered and behavior == 'events.mission-due-check':
                manifest['behaviors']['events.extra-expiry'] = dict(declaration, event_effect='fine-expiry')
                manifest['behaviors']['events.unregistered-expiry'] = dict(declaration)
            manifest['replacements']['hacker-elite:' + behavior] = behavior
            (pack / declaration['script']).write_text(script)
        write_json(pack / 'manifest.json', manifest); command.append(str(pack))
    result = subprocess.run(command, text=True, capture_output=True, timeout=180)
    assert result.returncode == 0, result.stderr
    if any(case.get('logging') for case in cases):
        assert result.stderr.count('Fine expiry published ')==1,result.stderr
        assert 'removed=1 legal-requests=2' in result.stderr,result.stderr
        assert 'Fine expiry committed id=2' in result.stderr,result.stderr
        assert 'Mission completed id=1' in result.stderr,result.stderr
        assert 'Mission completed id=2' not in result.stderr,result.stderr
    else:assert not result.stderr,result.stderr
    return json.loads(result.stdout)


def oracle(case, cadence=86400, all_fines=False, omit=False, equal_requests=False):
    now = case.get('now', 100000); deadline = case.get('event', 99999)
    rows = case.get('missions', []); remaining = list(range(1, len(rows)+1)); events = []
    sequence = 3
    for _ in range(2):
        if now <= deadline: break
        for index, row in enumerate(rows, 1):
            if index not in remaining or row is None or (not all_fines and now <= row.get('due', 1)): continue
            remaining.remove(index)
            if not omit:
                for kind, date in [('gateway-seizure-warning', now+(122 if equal_requests else 10680)),
                                   ('gateway-seizure', now+(122 if equal_requests else 10800))]:
                    events.append(dict(kind=kind, date=date, sequence=sequence, amount=row.get('amount', 500))); sequence += 1
        deadline += cadence
        event_sequence = sequence; sequence += 1
    if sequence == 3: event_sequence = 2
    events += [dict(kind='mission-due-check', date=deadline, sequence=event_sequence),
               dict(kind='loan-interest', date=4000000000, sequence=1)]
    events.sort(key=lambda row: (row['date'],row['sequence']))
    return dict(missions=remaining, events=events, next=sequence, world_next=now+2, message_delta=0, completed=0)


def daily_handler(body):
    return {'events.mission-due-check': f'''
return {{
    accepts = function(payload) return payload == "" end,
    dispatch = function(_, deadline)
        {body}
        return nil
    end
}}
'''}


with tempfile.TemporaryDirectory(prefix='he daily phase ') as temporary:
    root = Path(temporary)
    cases = [dict(), dict(event=100000, missions=[dict(due=1)]), dict(event=100001, missions=[dict(due=1)]),
             dict(missions=[dict(due=1), dict(due=100000), dict(due=99999), None]),
             dict(missions=[dict(due=100001)]), dict(now=400000, event=1),
             dict(missions=[dict(due=1,amount=-1001),dict(due=1,amount=0),dict(due=1,amount=2147483647)])]
    for case, actual in zip(cases, invoke(root,'default',cases), strict=True):
        expected = oracle(case); expected['messages'] = actual['messages']
        assert actual == expected, (case,actual,expected)
    paired_cases = [dict(now=now, event=99999, second_event=99999, missions=[
        dict(due=99998, amount=1000), dict(due=99999, amount=2000), dict(due=100000, amount=3000), None])
        for now in (99999, 100000)]
    equal, expired = invoke(root, 'paired', paired_cases)
    daily = lambda result: [event for event in result['events'] if event['kind']=='mission-due-check']
    assert equal['missions'] == [1, 2, 3, 4] and not any('amount' in e for e in equal['events']), equal
    assert daily(equal) == [dict(kind='mission-due-check', date=99999, sequence=seq) for seq in (2, 3)], equal
    assert expired['missions'] == [3, 4] and expired['completed'] == expired['message_delta'] == 0, expired
    requests = [e for e in expired['events'] if 'amount' in e]
    first_sequence = equal['next']
    assert requests == [
        dict(kind=kind, date=date, sequence=first_sequence + offset, amount=amount)
        for kind, date, offset, amount in [
            ('gateway-seizure-warning', 110680, 0, 1000),
            ('gateway-seizure-warning', 110680, 2, 2000),
            ('gateway-seizure', 110800, 1, 1000),
            ('gateway-seizure', 110800, 3, 2000)]
    ], expired
    assert daily(expired) == [dict(kind='mission-due-check', date=186399, sequence=seq)
                              for seq in (first_sequence + 4, first_sequence + 5)], expired
    legacy = daily_handler('host.apply(); host.reschedule(host.next_deadline())')
    assert invoke(root, 'legacy-handler', paired_cases, legacy) == [equal, expired]

    legacy_flow = 'missions.fine-expiry-legacy-flow'
    reject_flows = {
        'omitted-check': 'return {run=function() return nil end}',
        'partial-expiry': """return {run=function()
            assert(host.prepare_fine_expiry() == 2)
            host.schedule_fine_followup()
            host.remove_expired_fine()
        end}""",
    }
    for name, flow in reject_flows.items():
        assert invoke(root, name, [dict(paired_cases[1], expect_error=True)],
                      legacy | {legacy_flow: flow}) == [dict(error=True)]

    named_only = """return {bind = function(owner, name)
        if owner == "hacker-elite" and name == "mission-due-check" then
            assert(host.has_feature("fine-expiry-v2"))
            host.bind(name, false)
        end
        return nil
    end}"""
    registry = {'world.recurring-compatibility': named_only}
    named = daily_handler('host.expire_due_fines(); host.reschedule(host.fine_expiry_deadline(deadline))')
    assert invoke(root, 'named-only', paired_cases, named | registry) == [equal, expired]
    failure_case = [dict(paired_cases[1], expect_error=True)]
    assert invoke(root, 'omitted-original', failure_case, legacy | registry) == [dict(error=True)]

    duplicate = named_only.replace('host.bind(name, false)', 'host.bind(name, false); host.bind(name, false)')
    assert invoke(root, 'duplicate-compatibility', failure_case,
                  named | {'world.recurring-compatibility': duplicate}) == [dict(error=True)]

    defer = daily_handler('host.reschedule(host.fine_expiry_deadline(deadline) + 45)')
    deferred = invoke(root, 'deferred-handler', paired_cases[1:], defer)[0]
    assert deferred['missions'] == equal['missions'] and deferred['message_delta'] == deferred['completed'] == 0, deferred
    assert not any('amount' in event for event in deferred['events']), deferred
    assert daily(deferred) == [dict(kind='mission-due-check', date=186444, sequence=seq)
                               for seq in (first_sequence, first_sequence + 1)], deferred

    misuse = {
        'remove-first': 'host.prepare_fine_expiry(); host.remove_expired_fine()',
        'double-followup': 'host.prepare_fine_expiry(); host.schedule_fine_followup(); host.schedule_fine_followup()',
        'incomplete': 'host.prepare_fine_expiry(); host.schedule_fine_followup(); host.remove_expired_fine()',
        'mixed': 'host.prepare_fine_expiry(); host.expire_due_fines()',
    }
    for name, body in misuse.items():
        handler = daily_handler(body + '; host.reschedule(host.fine_expiry_deadline(deadline))')
        assert invoke(root, name, [dict(paired_cases[1], expect_error=True)], handler, effects=True) == [dict(error=True)]

    drop = daily_handler('host.expire_due_fines()')
    assert invoke(root, 'drop-enabled-phase', [dict(paired_cases[1], expect_error=True)], drop) == [dict(error=True)]

    failing = [dict(missions=[dict(due=1)],capacity=True), dict(missions=[dict(due=1)],last_sequence=True),
               dict(event=4294967295-4,now=4294967295-3)]
    for case in failing: case['expect_error'] = True
    assert invoke(root,'bounds',failing) == [dict(error=True)]*len(failing)
    assert invoke(root,'stale',[dict(missions=[dict(due=1)],stale=True)]) == [dict(stale=True)]
    paid = invoke(root,'mail-first',[dict(missions=[dict(due=1)],paid=True)],
                  {'missions.fine-payment':'return {evaluate=function(payer,amount) return "paid" end}'})[0]
    assert not paid.get('error') and paid['missions'] == [] and paid['completed'] == 1 and paid['message_delta'] == 1, paid
    assert [event['kind'] for event in paid['events']] == ['mission-due-check','loan-interest'], paid
    mixed=invoke(root,'mixed-diagnostics',[dict(missions=[dict(due=1),dict(due=1)],paid=True,logging=True)],
        {'missions.fine-payment':'return {evaluate=function(payer,amount) return "paid" end}'})[0]
    assert mixed['missions']==[] and mixed['completed']==1,mixed
    custom_cases = [dict(missions=[dict(due=100001),dict(due=1)]),dict(event=1,now=100000)]
    changes = {'missions.fine-expiry': expiry.replace('now > host.due(i)','true').replace('previous + day','previous+123'),
               'missions.fine-failure': failure.replace('now + 180 * 60','now + 122').replace('now + 178 * 60','now + 122')}
    for case, actual in zip(custom_cases,invoke(root,'custom',custom_cases,changes),strict=True):
        expected = oracle(case,cadence=123,all_fines=True,equal_requests=True); expected['messages'] = actual['messages']
        assert actual == expected,(case,actual,expected)
    row = dict(missions=[dict(due=1),dict(due=1,amount=501)],expect_error=True)
    for name, script in [('late',expiry.replace('host.fail(i)','host.fail(i);error("private")')),
                         ('cadence-error',expiry.replace('previous + day','error("private")')),
                         ('cadence-same',expiry.replace('previous + day','previous'))]:
        assert invoke(root,name,[row],{'missions.fine-expiry':script}) == [dict(error=True)]
    broken_check = expiry.replace('local function check(now)',
                                  'local function check(now)\n        if host.mission_count() == 0 then error("private") end')
    assert invoke(root,'empty-check',[dict(expect_error=True)],{'missions.fine-expiry':broken_check}) == [dict(error=True)]
    broken_child = failure.replace('local terminal','if amount==501 then error("private") end;local terminal')
    assert invoke(root,'child-late',[row],{'missions.fine-failure':broken_child}) == [dict(error=True)]
    no_requests = {'missions.fine-failure': 'return {schedule=function() return nil end}'}
    full = invoke(root, 'full-assignment-list', [dict(missions=[dict(due=1)] * 256)], no_requests)[0]
    assert full['missions'] == [] and [e['kind'] for e in full['events']] == ['mission-due-check', 'loan-interest'], full
    continued = invoke(root, 'continued', [dict(reload=True)], no_requests)[0]
    assert not continued.get('error'), continued
    cursor = lambda result: next(event for event in result['events'] if event['kind']=='mission-due-check')
    assert cursor(continued)['date'] == 186399 and cursor(continued['continued'])['date'] == 359199, continued
    for name, cadence, replacements in [
            ('default-resume', 86400, None),
            ('custom-resume', 123, {'missions.fine-expiry': expiry.replace('previous + day', 'previous + 123')})]:
        first_due = 99999 + cadence
        replay = dict(missions=[dict(due=100000), dict(due=100001, amount=501), None],
                      continue_at=first_due + 1)
        live, restored = invoke(root, name, [replay, dict(replay, reload=True)], replacements)
        assert live == restored, (live, restored)
        assert live['missions'] == [1, 2, 3] and live['continued']['missions'] == [3], live
        assert cursor(live)['date'] == first_due and cursor(live['continued'])['date'] == first_due + cadence, live
        ordered = [e for e in live['continued']['events'] if 'amount' in e]
        assert [e['amount'] for e in ordered] == [500, 501, 500, 501], ordered
        assert [e['sequence'] for e in ordered] == [cursor(live)['sequence'] + delta for delta in (1, 3, 2, 4)], ordered
    alternate = 'org.example.fine-dispatch:missions.alternate-expiry'
    alternate_body = f"""
        for _ = 1, host.select_fine_expiry("{alternate}") do
            host.schedule_fine_followup()
            host.remove_expired_fine()
        end
        host.reschedule(host.event_deadline("{alternate}"))
    """
    alternate_rule = expiry.replace('now > host.due(i)', 'now + 1 > host.due(i)').replace('previous + day', 'previous + 90')
    selected_handler = daily_handler(alternate_body)
    rules = {'missions.alternate-expiry': alternate_rule}
    live, restored = invoke(root, 'selected-rule', [
        dict(missions=[dict(due=100000), dict(due=100002, amount=501), None], continue_at=100090),
        dict(missions=[dict(due=100000), dict(due=100002, amount=501), None], continue_at=100090, reload=True),
    ], selected_handler, rules=rules)
    assert live == restored and live['missions'] == [2, 3] and live['continued']['missions'] == [3], (live, restored)
    assert cursor(live)['date'] == 100089 and cursor(live['continued'])['date'] == 100179, live
    selector = {'missions.fine-expiry-compatibility':
                f'return {{select=function() host.bind("{alternate}"); return nil end}}'}
    staged = daily_handler("""
        for _ = 1, host.prepare_fine_expiry() do
            host.schedule_fine_followup()
            host.remove_expired_fine()
        end
        host.reschedule(host.fine_expiry_deadline(deadline))
    """)
    replay = dict(missions=[dict(due=100000), dict(due=100002, amount=501), None],
                  continue_at=100090, reload=True)
    for name, handler, effects in [('legacy-immediate', legacy, False), ('legacy-staged', staged, True)]:
        assert invoke(root, name, [replay], handler | selector, rules=rules, effects=effects) == [restored]

    invalid_cadence = alternate_rule.replace('previous + 90', 'previous')
    assert invoke(root, 'legacy-invalid-cadence', failure_case, staged | selector,
                  rules={'missions.alternate-expiry': invalid_cadence}, effects=True) == [dict(error=True)]
    for name, body in [
        ('foreign-rule', alternate_body.replace(alternate, 'org.example.other:missions.alternate-expiry')),
        ('absent-rule', alternate_body.replace(alternate, 'missions.unknown-expiry')),
        ('duplicate-rule', f'host.select_fine_expiry("{alternate}");' + alternate_body),
    ]:
        assert invoke(root, name, [row], daily_handler(body), rules=rules) == [dict(error=True)]

    rollback = dict(missions=[dict(due=100010), dict(due=100010, amount=501), None],
                    continue_at=100090, reload=True, expect_continuation_error=True)
    late_failure = dict(selected_handler, **{'missions.fine-failure': broken_child})
    result = invoke(root, 'restored-selected-rule-rollback', [rollback], late_failure, rules=rules)[0]
    assert result['continuation_rejected'] and result['missions'] == [1, 2, 3], result
    handler = Path(__file__).parent / 'fixtures/fine-followup/handler.lua'
    followup_cases = [
        dict(missions=[dict(due=1, amount=501), dict(due=100001, amount=701), None],
             continue_at=186400, reload=True),
        dict(missions=[dict(due=100010, amount=501), dict(due=100010, amount=999), None],
             continue_at=186400, reload=True, expect_continuation_error=True),
    ]
    named_followup = invoke(root, 'named-followup-after-restore', followup_cases,
                            {'events.mission-due-check': handler.read_text()}, followup=True)
    registered_cases = [
        dict(case, event=4000000004, extra_event=dict(
            owner='org.example.fine-dispatch', name='extra-expiry', date=99999))
        for case in followup_cases
    ]
    registered_cases.append(dict(registered_cases[0], reload=False, expect_error=True, extra_event=dict(
        owner='org.example.fine-dispatch', name='unregistered-expiry', date=99999)))
    invoke(root, 'registered-followup-after-restore', registered_cases,
           {'events.mission-due-check': handler.read_text()},
           followup=True, registered=True, rules={'missions.fine-expiry': expiry})
    followup_selector = {'missions.fine-followup-compatibility':
                         'return {select=function() host.bind("org.example.fine-dispatch:missions.alternate-followup"); return nil end}'}
    for name, handler, effects in [('immediate', legacy, False), ('staged', staged, True)]:
        actual = invoke(root, f'legacy-followup-{name}', followup_cases, handler | followup_selector,
                        effects=effects, followup=True)
        assert actual == named_followup, (name, actual, named_followup)
    replay = dict(missions=[dict(due=100000, amount=501), None, dict(due=100001, amount=701)],
                  continue_at=186400, reload=True)
    assert '  for i = 0, host.mission_count() - 1 do' in expiry
    compacting = expiry.replace('  for i = 0, host.mission_count() - 1 do',
                               '  local i = 0\n  while i < host.mission_count() do')
    compacting = compacting.replace('      host.fail(i)', '      host.fail(i)\n    else\n      i = i + 1')
    scenario = 'fine_expiry_indices.lua'
    invoke(root, 'stable-index-replay', [replay], scenario=scenario)
    invoke(root, 'compacting-index-replay', [replay], {'missions.fine-expiry': compacting},
           stable_indices=False, scenario=scenario)
    print('Daily due dispatch, mail-first order, strict boundaries, two-pass cadence, custom policy, rollback, stale authority and saved continuation passed')
