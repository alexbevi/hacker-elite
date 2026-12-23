# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent native legal request order, captured payloads and saved execution."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

MAX = 2**32-1


def case(**values):
    return dict(now=100, action=24, actor='person', **values)


def oracle(test, custom=False):
    if test.get('cancelled'):
        return dict(error=True, failure=4)
    if test.get('missing_person') or test.get('missing_computer'):
        return dict(error=True)
    now, player = test['now'], test['actor'] == 'player'
    if not custom and test.get('unknown_gateway') and player and test['action'] & 24:
        return dict(error=True, failure=0)
    name = {'player': 'PLAYER', 'person': 'Saved owner é', 'mailbox': 'internal@Fixture Company.net'}[test['actor']]
    events = []
    def emit(kind, date, warning, text, reverse=False):
        terminal = dict(kind=kind, date=date, sequence=0, name=name, reason=text,
                        wrapped=None, address='10.20.30.41' if kind == 'arrest' else None,
                        gateway=-(2**31) if kind == 'gateway-seizure' else None)
        wrapped = dict(terminal, kind=kind+'-warning', date=warning, wrapped=date)
        events.extend([terminal, wrapped] if reverse else [wrapped, terminal])
    if custom:
        emit('arrest', now+7, now+7, 'Lua legal response at Fixture Internal', True)
    else:
        text = ('Hacking' if player else 'hacking') + ' into the Fixture Internal.\n'
        if test['action'] & 8:
            emit('gateway-seizure' if player else 'arrest', now+180*60, now+178*60, text)
        if test['action'] & 16:
            emit('gateway-seizure' if player else 'shot-by-feds', now+5*60, now+4*60, text)
    if events and (test.get('full') or test.get('last_sequence')):
        return dict(error=True, failure=0)
    if any(e['date'] > MAX for e in events):
        return dict(error=True, failure=0)
    for sequence, event in enumerate(events, 2):
        event['sequence'] = sequence
    return sorted(events, key=lambda e: (e['date'], e['sequence']))


def invoke(binary, data, base, root, cases, replacement=None, restart=False):
    write_json(root/'cases.json', cases)
    args = [str(binary), str(data), str(base), str(root)]
    if replacement:
        args.append(str(replacement))
    if restart:
        args.append('restart')
    result = subprocess.run(args, capture_output=True, text=True, cwd=root, timeout=120)
    assert all(private not in result.stdout+result.stderr for private in
               ['caught-legal-private-key', 'caught-legal-private-marker'])
    assert result.returncode == 0, result.stderr
    assert not result.stdout and not result.stderr, result
    return None if restart else json.loads((root/'observed.json').read_text())


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    cases = [dict(now=100, action=action, actor=actor, agent=agent)
             for action, (actor, agent) in itertools.product(range(32),
                 [('player', False), ('person', False), ('person', True), ('mailbox', False)])]
    cases += [dict(now=now, action=action, actor=actor) for now, action, actor in itertools.product(
        [1, MAX-10800, MAX-10799, MAX-300, MAX-299, MAX], [0, 8, 16, 24], ['player', 'person'])]
    cases += [dict(now=100, action=action, actor=actor, **{flag: True})
              for flag, action, actor in itertools.product(
                  ['unknown_gateway', 'full', 'last_sequence', 'cancelled'], [0, 8, 16, 24], ['player', 'person'])]
    cases += [case(**{flag: True}) for flag in ['missing_person', 'missing_computer']]
    with tempfile.TemporaryDirectory(prefix='he caught legal ') as folder:
        root = Path(folder)
        for test, actual in zip(cases, invoke(binary, data, base, root, cases), strict=True):
            assert actual == oracle(test), (test, actual, oracle(test))
        model = json.loads((base/'manifest.json').read_text())
        native = behavior_script(base, 'world.caught-legal').read_text()
        reason = 'org.hackerelite.base:caught.legal.person.reason'
        custom = '''local calls=0
return {schedule=function(action,now,player)
calls=calls+1;if calls~=1 then error('retained VM') end
local event=host.event('arrest',now+7,'org.example.caught:reason')
host.schedule(event);host.warning(event,now+7);return nil end}'''
        scripts = {
            'custom': custom,
            'module-error': 'error("caught-legal-private-marker")',
            'module-host': 'host.event("arrest",1,"'+reason+'")\n'+native,
            'late-error': native.replace('return nil', 'error("caught-legal-private-marker")'),
            'budget': native.replace('return nil', 'while true do end'),
            'heap': native.replace('return nil', 'local s=string.rep("x",2000000)'),
            'host-budget': native,
            'missing-feature': native,
            'schema': native,
            'invalid-kind': native.replace('"arrest"', '"unknown"'),
            'invalid-date': native.replace('now + 180 * 60', '0'),
            'wrong-date-type': native.replace('now + 180 * 60', '"2010"'),
            'capture-limit': f'return {{schedule=function(a,n,p) for i=1,257 do host.event("arrest",n+1,"{reason}") end;return nil end}}',
            'invalid-warning-date': native.replace('now + 178 * 60', '4294967296'),
            'invalid-catalog': native.replace('org.hackerelite.base:caught.legal.person.reason', 'org.example.caught:missing'),
            'foreign-catalog': native.replace('org.hackerelite.base:caught.legal.person.reason', 'org.example.foreign:reason'),
            'double-warning': native.replace('host.warning(event, now + 178 * 60)', 'host.warning(event, now+1);host.warning(event,now+1)'),
            'double-event': native.replace('host.schedule(event)', 'host.schedule(event);host.schedule(event)'),
            'negative-handle': native.replace('host.schedule(event)', 'host.schedule(-1)'),
            'large-handle': native.replace('host.schedule(event)', 'host.warning(256,now+1)'),
            'no-rng': native.replace('return nil', 'host.random(1,1)'),
            'no-status': native.replace('return nil', 'host.status(1)'),
            'empty': 'return {schedule=function(a,n,p) return nil end}',
            'event-only': f'return {{schedule=function(a,n,p) local e=host.event("arrest",n+10,"{reason}");host.schedule(e);return nil end}}',
            'warning-only': f'return {{schedule=function(a,n,p) local e=host.event("arrest",n+10,"{reason}");host.warning(e,n+3);return nil end}}',
            'discarded': f'return {{schedule=function(a,n,p) host.event("arrest",n+10,"{reason}");return nil end}}',
        }
        for name, source in scripts.items():
            pack = root/name
            manifest = gameplay_pack(pack)
            manifest.update(id='org.example.caught', dependencies={'org.hackerelite.base': model['version']})
            manifest['requires'] += ['caught-legal-v1', 'messageformat-v1']
            declaration = copy.deepcopy(model['behaviors']['world.caught-legal'])
            declaration['script'] = 'scripts/flow.lua'
            if name == 'schema': declaration['state_schema'] = 1
            if name == 'missing-feature': manifest['requires'].remove('caught-legal-v1')
            if name == 'host-budget': declaration['limits']['host_calls'] = 2
            manifest['behaviors'] = {'legal': declaration}
            manifest['replacements'] = {'org.hackerelite.base:world.caught-legal': 'legal'}
            write_json(pack/'manifest.json', manifest)
            write_json(pack/'locales/en.json', dict(format_version=1, locale='en', messages={
                'reason': dict(format='icu-mf1', text='Lua legal response at {computer}', arguments={'computer': 'string'})}))
            (pack/'scripts/flow.lua').write_text(source)
            chosen = cases if name == 'custom' else [case()]
            for test, actual in zip(chosen, invoke(binary, data, base, root, chosen, pack), strict=True):
                if name == 'custom':
                    expected = oracle(test, True)
                elif name in ['empty', 'discarded']:
                    expected = []
                elif name in ['event-only', 'warning-only']:
                    expected = [dict(kind='arrest' + ('-warning' if name == 'warning-only' else ''),
                                     date=103 if name == 'warning-only' else 110, sequence=2,
                                     name='Saved owner é', reason='hacking into the Fixture Internal.\n',
                                     wrapped=110 if name == 'warning-only' else None, address='10.20.30.41', gateway=None)]
                else:
                    expected = dict(error=True)
                    if name not in ['schema', 'missing-feature']:
                        expected['failure'] = {'budget': 1, 'heap': 2, 'host-budget': 3}.get(name, 0)
                assert actual == expected, (name, test, actual, expected)
        invoke(binary, data, base, root, [], root/'module-error', restart=True)
        print(f'{len(cases)} default/custom scheduling vectors, {len(scripts)} scoped providers and fresh-process due execution passed')
