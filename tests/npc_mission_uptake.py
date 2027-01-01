# SPDX-License-Identifier: GPL-3.0-or-later
"""Live NPC uptake, assignment ordering and saved named-attempt continuation."""
import copy
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
from archive_probe import archive
from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def fixtures(root, base):
    dataset = root / 'dataset'
    dataset.mkdir()
    scenario = Path(__file__).parent / "lua/scenarios/npc_uptake_dispatch.lua"
    shutil.copyfile(scenario, root / scenario.name)
    data = [('data/wordlist.txt', b'amber birch cedar dawn ember'),
            ('data/fornames.txt', b'Ada Robin discarded'),
            ('data/surnames.txt', ' '.join(f'Surname{i}' for i in range(160)).encode() + b' discarded'),
            ('data/agentaliases.txt', ' '.join(f'Alias{i}' for i in range(80)).encode() + b' discarded')]
    for name in ['data', 'graphics', 'loading', 'sounds', 'music', 'fonts']:
        entries = data if name == 'data' else [('graphics/worldmaplarge_mask_defcon.tif', tiff(1, 1, 3, bytes([255, 255, 255])))] if name == 'graphics' else []
        (dataset / (name + '.dat')).write_bytes(archive(entries))
    model = json.loads((base / 'manifest.json').read_text())
    dispatch = behavior_script(base, 'missions.npc-dispatch').read_text()
    assignment = behavior_script(base, 'missions.npc-assignment').read_text()

    def wrap(body):
        return 'local m=(function() ' + dispatch + ' end)();' + body + ';return m'

    named_handler = '''local rule = "org.example.uptake-custom:alternate.npc-dispatch"
return {
    accepts = function(payload) return payload == "" end,
    dispatch = function()
        if host.select_npc_dispatch(rule) then host.queue_npc_dispatch_attempt() end
        host.complete_npc_dispatch()
        host.reschedule(host.event_deadline(rule))
        return nil
    end
}'''

    replacements_by_pack = {
        'custom': {
            'alternate.npc-dispatch': ('npc-mission-dispatch-v3', wrap('''m.choose_agent=function()return 1 end;
m.choose_mission=function(now,notified)host.assign(0);host.attempt(notified+17);return nil end;
m.next_deadline=function(date)return date+28813 end''')),
            'missions.npc-assignment': ('npc-mission-assignment-v1', '''return {assign=function()
host.pay(host.random(-7,-7),"hacker-elite:mail.payment.description");return nil end}'''),
            'events.npc-dispatch': ('pack-npc-dispatch-effects-v1', named_handler),
        },
        'registered': {
            'alternate.npc-dispatch': ('npc-mission-dispatch-v3', wrap(
                'm.next_deadline=function(date)return date+28813 end')),
            'events.npc-dispatch': ('pack-npc-dispatch-effects-v1',
                named_handler.replace('org.example.uptake-custom', 'org.example.uptake-registered')),
        },
        'invalid-attempt-event': {
            'events.npc-dispatch': ('pack-npc-dispatch-effects-v1', named_handler.replace(
                'org.example.uptake-custom:alternate.npc-dispatch', 'missions.npc-dispatch').replace(
                'host.queue_npc_dispatch_attempt()', 'host.queue_npc_attempt("npc-dispatch")')),
        },
        'handler-legacy': {'events.npc-dispatch': (None, '''return {
accepts=function(p)return p=="" end,
dispatch=function()host.apply();host.reschedule(host.next_deadline());return nil end}''')},
        'handler-cadence': {
            'missions.npc-dispatch': ('npc-mission-dispatch-v3', wrap('m.next_deadline=function()error("npc-uptake-private")end')),
            'events.npc-dispatch': (None, '''return {
accepts=function(p)return p=="" end,
dispatch=function(_,deadline)
    host.dispatch_npc_mission()
    host.reschedule(deadline+28800+45)
    return nil
end}'''),
        },
        'event-error': {'events.npc-dispatch': (None,
            'return {accepts=function(p)return p=="" end,'
            'dispatch=function()host.dispatch_npc_mission();error("npc-uptake-private")end}')},
        'incomplete-event': {'events.npc-dispatch': ('npc-dispatch-effects-v1',
            'return {accepts=function(p)return p=="" end,'
            'dispatch=function(_, date) if host.prepare_npc_dispatch() then host.queue_npc_dispatch_attempt() end; '
            'host.reschedule(host.npc_dispatch_deadline(date)); return nil end}')},
        'skip-flow': {'missions.npc-dispatch-flow': (None, 'return {run=function() return nil end}')},
        'resolution-create': {'missions.investigator-resolution': ('investigator-resolution-v1',
            'return {run=function(has_selection) assert(has_selection); host.create_agent(); return nil end}')},
        'resolution-rejected': {'missions.investigator-resolution': ('investigator-resolution-v1',
            'return {run=function(has_selection) assert(has_selection); host.create_agent(); '
            'error("npc-uptake-private") end}')},
        'early-selection': {'missions.npc-dispatch-flow': (None,
            'return {run=function() host.choose_mission(); return nil end}')},
        'missing-attempt': {'missions.npc-dispatch-flow': (None,
            'return {run=function() host.prepare_investigator(); host.choose_mission(); return nil end}')},
        'duplicate-attempt': {'missions.npc-dispatch-flow': (None, '''return {run=function()
            host.prepare_investigator()
            assert(host.choose_mission())
            host.queue_attempt()
            host.queue_attempt()
            return nil
        end}''')},
        'assignment-error': {'missions.npc-assignment': ('npc-mission-assignment-v1', assignment.replace('return nil', 'error("npc-uptake-private")'))},
        'assignment-budget': {'missions.npc-assignment': ('npc-mission-assignment-v1', assignment.replace('return nil', 'while true do end'))},
        'assignment-double': {'missions.npc-assignment': ('npc-mission-assignment-v1', assignment.replace('host.links()', 'host.links();host.links()'))},
        'delay-error': {'missions.npc-dispatch': ('npc-mission-dispatch-v3', wrap('m.choose_mission=function()host.assign(0);host.attempt(0);return nil end'))},
        'cadence-error': {'missions.npc-dispatch': ('npc-mission-dispatch-v3', wrap('m.next_deadline=function()error("npc-uptake-private")end'))},
        'factory-error': {'world.person-factory': ('person-factory-v1', 'error("npc-uptake-private")')},
    }
    staged = replacements_by_pack['incomplete-event']['events.npc-dispatch'][1].replace(
        'host.reschedule', 'host.complete_npc_dispatch(); host.reschedule')
    alternate = dispatch.replace('host.attempt(notified + (', 'host.attempt(notified + 17 + (')
    for name, handler, next_date in (
        ('compat-immediate', replacements_by_pack['handler-legacy']['events.npc-dispatch'], 'date + 480 * 60 + 13'),
        ('compat-staged', ('npc-dispatch-effects-v1', staged), 'date + 480 * 60 + 13'),
        ('compat-bad-cadence', ('npc-dispatch-effects-v1', staged), 'date'),
    ):
        replacements_by_pack[name] = {
            'events.npc-dispatch': handler,
            'alternate.npc-dispatch': ('npc-mission-dispatch-v3', alternate.replace('date + 480 * 60', next_date)),
            'missions.npc-dispatch-compatibility': ('npc-dispatch-rule-selector-v1',
                f'return {{select=function() host.bind("org.example.uptake-{name}:alternate.npc-dispatch"); return nil end}}'),
        }
    for name, body in {
        'compat-flow-incomplete': 'assert(host.prepare_npc_dispatch()); host.queue_npc_dispatch_attempt()',
        'compat-flow-failed': 'assert(host.prepare_npc_dispatch()); host.queue_npc_dispatch_attempt(); '
                              'host.complete_npc_dispatch(); while true do end',
    }.items():
        replacements_by_pack[name] = {
            'events.npc-dispatch': replacements_by_pack['handler-legacy']['events.npc-dispatch'],
            'missions.npc-dispatch-legacy-flow': ('legacy-npc-dispatch-flow-v1',
                f'return {{run=function() {body}; return nil end}}'),
        }
    for name, replacements in replacements_by_pack.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.uptake-' + name
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['behaviors'], pack['replacements'] = {}, {}
        for index, (target, (feature, code)) in enumerate(replacements.items()):
            if feature and feature not in pack['requires']:
                pack['requires'].append(feature)
            if (feature in {'npc-dispatch-effects-v1', 'legacy-npc-dispatch-flow-v1', 'pack-npc-dispatch-effects-v1'}
                    and 'npc-mission-dispatch-v3' not in pack['requires']):
                pack['requires'].append('npc-mission-dispatch-v3')
            if feature == 'pack-npc-dispatch-effects-v1':
                pack['requires'].append('pack-event-cadence-v1')
            if feature == 'investigator-resolution-v1':
                pack['requires'].append('npc-mission-dispatch-v3')
            alternate = target == 'alternate.npc-dispatch'
            original = 'missions.npc-dispatch' if alternate else target
            declaration = copy.deepcopy(model['behaviors'][original])
            declaration.pop('imports', None)
            declaration.pop('event_effect', None)
            declaration['script'] = f'scripts/rule{index}.lua'
            key = target if alternate else f'rule{index}'
            pack['behaviors'][key] = declaration
            if name == 'registered' and target == 'events.npc-dispatch':
                attempt = copy.deepcopy(model['behaviors']['events.npc-attempt'])
                attempt.pop('imports', None)
                attempt['script'] = 'scripts/alternate-attempt.lua'
                pack['behaviors']['events.alternate-attempt'] = attempt
                (folder / attempt['script']).write_text('''return {
accepts=function(payload) return payload ~= "" end,
dispatch=function() host.apply(); return nil end}''', encoding='utf-8')
                alternate_script = 'scripts/alternate-uptake.lua'
                pack['behaviors']['events.alternate-uptake'] = dict(declaration, script=alternate_script,
                                                                  event_effect='npc-dispatch')
                (folder / alternate_script).write_text(code.replace('host.queue_npc_dispatch_attempt()',
                    'host.queue_npc_attempt("alternate-attempt")'), encoding='utf-8')
            if not alternate:
                pack['replacements']['hacker-elite:' + target] = key
            (folder / declaration['script']).write_text(code)
        if name in {'registered', 'invalid-attempt-event'}:
            pack['requires'].append('pack-npc-dispatch-attempt-v1')
        write_json(folder / 'manifest.json', pack)
    key = 'desktop.bank.account.balance.label'
    pack, _ = translation_fixture(root / 'translation', namespace='hacker-elite', locale='en',
                                  messages={key: 'NPC balance'}, replaces=[key])
    pack['dependencies']['hacker-elite'] = model['version']
    write_json(root / 'translation/manifest.json', pack)


if __name__ == '__main__':
    binary, data, base, font = (Path(p).resolve() for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='he npc uptake é ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        results = []
        for run, flags in [('on', ['--logging']), ('off', [])]:
            result = subprocess.run([str(binary), str(data), str(base), str(root), run, str(font), *flags], capture_output=True, text=True, timeout=240)
            assert result.returncode == 0, result.stderr
            assert len(result.stdout.splitlines()) == 9 and all(re.fullmatch(r'[0-9a-f]{64}', line) for line in result.stdout.splitlines()), result.stdout
            assert all(secret not in result.stderr for secret in ['npc-uptake-private', 'old-npc-secret', 'new-npc-secret', 'new-public-secret', 'ordinary-private-key']), result.stderr
            if flags:
                observed = re.findall(
                    r'NPC uptake committed .*? next-date=(\d+).*? event=(\d+) due=(\d+)', result.stderr)
                assert [(int(next_date) - int(due), int(sequence)) for next_date, sequence, due in observed] == (
                    [(28800, 5)] * 8 + [(28813, 5)]
                ), result.stderr
                assert 'created=1' in result.stderr and 'advance-known=1 advance=-7' in result.stderr, result.stderr
                assert 'NPC attempt committed' in result.stderr and 'outcome=caught' in result.stderr, result.stderr
            else:
                assert not result.stderr, result.stderr
            results.append(result.stdout)
        assert results[0] == results[1], results
        for phase in ['recurring', 'recurring-restart']:
            result = subprocess.run([str(binary), str(data), str(base), str(root), phase, str(font)], capture_output=True, text=True, timeout=180)
            assert result.returncode == 0 and not result.stderr, result.stderr
        homes = ['on', 'off', 'default-uninterrupted', 'default-restarted', 'custom-uninterrupted', 'custom-restarted']
        before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for home in homes for p in (root / home).rglob('*') if p.is_file()}
        result = subprocess.run([str(binary), str(data), str(base), str(root), 'inspect', str(font)], capture_output=True, text=True, timeout=120)
        assert result.returncode == 0 and not result.stderr, result.stderr
        assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in before}, 'Fresh inspection rewrote saved uptake'
    print('NPC uptake, rollback, logging equality and default/custom recurring process-restart/account-UI acceptance passed')
