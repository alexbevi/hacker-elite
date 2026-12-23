# SPDX-License-Identifier: GPL-3.0-or-later
"""NPC bounce evidence and selected file attempts through saved world updates."""
import copy
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def preorder(values, key):
    nodes = []
    for value in values:
        node = [value, None, None]
        if not nodes:
            nodes.append(node)
            continue
        at = nodes[0]
        while True:
            side = 1 if key(value).encode() <= key(at[0]).encode() else 2
            if at[side] is None:
                at[side] = node
                break
            at = at[side]
    ordered, pending = [], nodes[:1]
    while pending:
        at = pending.pop()
        ordered.append(at[0])
        if at[2] is not None:
            pending.append(at[2])
        if at[1] is not None:
            pending.append(at[1])
    return ordered


def model(value):
    state = copy.deepcopy(value)
    seed, owner, now = state['seed'], state['owner'], state['date']

    def random_number(bound):
        nonlocal seed
        seed ^= seed >> 13
        seed ^= seed << 21 & 0xffffffff
        seed ^= seed >> 11
        seed &= 0xffffffff
        return ((seed * 0xdeadbf03) & 0x7fffffff) * bound // (1 << 31) if bound > 0 else bound - 1

    banks = state['banks']

    def append(address, source, kind, suspicious=0, data=None):
        log = dict(date=now, source=source, owner=owner, type=kind,
                   suspicious=suspicious, data=[data, None, None])
        banks[address].append([copy.deepcopy(log), copy.deepcopy(log)])

    skill = state['skill']
    bound = abs(skill) // 3
    draw = random_number(-bound if skill < 0 else bound)
    route = [state['local']]
    first_by_name = {}
    for computer in state['computers']:
        first_by_name.setdefault(computer['name'], computer)
    candidates = (first_by_name[c['name']] for c in preorder(state['computers'], lambda c: c['name']))
    eligible = [c['address'] for c in candidates
                if c['type'] & 14 and c['running'] and c['targetable'] and c['company'] != 'Government']
    for _ in range(draw + 2):
        while True:
            address = eligible[random_number(len(eligible))]
            if address not in route and address != state['target']:
                route.append(address)
                break
    if state['target'] not in route:
        route.append(state['target'])
    for at, address in enumerate(route):
        if address not in banks:
            continue
        if at == len(route) - 1:
            append(address, route[at - 1], 2)
        else:
            append(address, 'LOCAL' if at == 0 else route[at - 1], 4 if at == 0 else 5, data=route[at + 1])
    at = random_number(draw + 1)
    source = route[0] if at < 0 else route[at]
    if at == -1:
        bank_index = 0
    elif at < -1:
        bank_index = 1
    else:
        bank_index = at + 1
    selected = banks[route[bank_index]]
    for slot in range(len(selected)):
        log = selected[slot][0]
        if log is None or log['owner'] != owner or log['source'] != source:
            continue
        date = log['date']
        if state['skill'] in (2, 3):
            selected[slot][0] = dict(date=date, source='Unknown', owner=owner, type=-1, suspicious=0, data=[None] * 3)
        elif state['skill'] >= 4:
            selected[slot][0] = None
            other = next((pair[0] for pair in selected if pair[0] is not None and pair[0]['source'] != source), None)
            if other is not None:
                selected[slot][0] = copy.deepcopy(other)
                selected[slot][0].update(date=date, suspicious=0)
            else:
                locations = preorder(state['locations'], lambda address: address)
                address = locations[random_number(len(locations))]
                selected[slot][0] = dict(date=date, source=address, owner=' ', type=1, suspicious=0,
                                         data=['Accessed File', None, None])
    target = banks[route[-1]]
    suspicious = 0
    tracing = next(c['action'] for c in state['computers'] if c['address'] == route[-1]) > 0
    if tracing:
        suspicious = 1
        for pair in reversed(target):
            log = pair[0]
            if log is None:
                continue
            if log['date'] + 300 < now:
                break
            if log['type'] == 2 and log['owner'] == owner and log['source'] == route[-2]:
                log['suspicious'] = pair[1]['suspicious'] = 1
                suspicious = 0
                break
    append(route[-1], route[-2], 3, suspicious)
    return dict(seed=seed, route=route, cleanup=bank_index, banks=banks)


def fixtures(root, base):
    dataset = root / 'dataset'
    dataset.mkdir()
    for name in ['data', 'graphics', 'loading', 'sounds', 'music', 'fonts']:
        entries = [('data/wordlist.txt', b'amber birch cedar dawn ember')] if name == 'data' else []
        if name == 'graphics':
            entries = [('graphics/worldmaplarge_mask_defcon.tif', tiff(1, 1, 3, bytes([255] * 3)))]
        (dataset / (name + '.dat')).write_bytes(archive(entries))
    (root / 'ui').mkdir()
    desktop_fixtures(root / 'ui', base)
    model = json.loads((base / 'manifest.json').read_text())
    attempt = behavior_script(base, 'missions.npc-attempt').read_text()
    connection = behavior_script(base, 'world.npc-connection').read_text()

    def late(target, export, marker):
        source = (base / model['behaviors'][target]['script']).read_text()
        return f'local m=(function() {source} end)();local old=m.{export};m.{export}=function(...)old(...);error("{marker}")end;return m'

    replacements = {
        'custom': {
            'missions.npc-attempt': ('npc-mission-attempt-v1', attempt.replace('host.format()', '')),
            'world.npc-connection': ('npc-connection-v1', '''return {establish=function(skill,target)
host.reset();host.hop("relay-0");host.hop(target)
if host.trace_speed() ~= 10 then error("Legacy trace speed query changed") end
host.connect(false);host.disconnect();host.reset();return nil end}'''),
        },
        'birth': {'world.npc-connection': ('npc-connection-v1', '''return {establish=function(skill,target)
host.reset();local c=host.internal_services(0);host.hop(host.computer_text(c,"address"));host.hop(target);
host.connect(true);host.disconnect();host.reset();return nil end}''')},
        'retained': {'missions.npc-attempt': ('npc-mission-attempt-v1', 'return {attempt=function()return false end}')},
        'attempt-late': {'missions.npc-attempt': ('npc-mission-attempt-v1', attempt.replace('return true', 'error("npc-files-private")'))},
        'connection-late': {'world.npc-connection': ('npc-connection-v2', connection.replace('host.disconnect()', 'error("npc-files-private")'))},
        'logs-late': {'world.access-logs': ('access-logs-v5', late('world.access-logs', 'disconnect', 'npc-files-private'))},
        'completion-late': {'missions.generate': ('mission-generation-v16', late('missions.generate', 'file_completed', 'npc-files-private'))},
        'connection-module': {'world.npc-connection': ('npc-connection-v2', 'host.reset();' + connection)},
        'connection-budget': {'world.npc-connection': ('npc-connection-v1', 'return {establish=function()while true do end end}')},
        'connection-phase': {'world.npc-connection': ('npc-connection-v2', connection.replace('host.disconnect()', 'host.connect(true);host.disconnect()'))},
        'connection-bank': {'world.npc-connection': ('npc-connection-v2', connection.replace('host.bank(bank)', 'host.bank(256)'))},
        'connection-incomplete': {'world.npc-connection': ('npc-connection-v1', 'return {establish=function()host.reset();return nil end}')},
        'attempt-budget': {'missions.npc-attempt': ('npc-mission-attempt-v1', 'return {attempt=function()while true do end end}')},
        'attempt-result': {'missions.npc-attempt': ('npc-mission-attempt-v1', attempt.replace('return true', 'return nil'))},
        'attempt-double': {'missions.npc-attempt': ('npc-mission-attempt-v1', attempt.replace('host.establish()', 'host.establish();host.establish()'))},
    }
    for name, rules in replacements.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.npc-files-' + name
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        pack['behaviors'], pack['replacements'] = {}, {}
        for index, (target, (feature, source)) in enumerate(rules.items()):
            pack['requires'].append(feature)
            declaration = copy.deepcopy(model['behaviors'][target])
            if target=='world.access-logs':
                declaration['exports'].pop('console')
                declaration['exports'].pop('file_row')
            declaration['script'] = f'scripts/rule{index}.lua'
            pack['behaviors'][f'rule{index}'] = declaration
            pack['replacements']['org.hackerelite.base:' + target] = f'rule{index}'
            (folder / declaration['script']).write_text(source)
        write_json(folder / 'manifest.json', pack)
    key = 'remote.files.header.filename'
    pack, _ = translation_fixture(root / 'translation', namespace='org.hackerelite.base', locale='en',
                                  messages={key: 'NPC files'}, replaces=[key])
    pack['dependencies']['org.hackerelite.base'] = model['version']
    write_json(root / 'translation/manifest.json', pack)


if __name__ == '__main__':
    binary, data, base, font = (Path(p).resolve() for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='he NPC files é ') as folder:
        root = Path(folder)
        fixtures(root, base)
        outputs = []
        for run, flags in [('on', ['--logging']), ('off', [])]:
            result = subprocess.run([str(binary), str(data), str(base), str(root), run, str(font), *flags],
                                    capture_output=True, text=True, timeout=300)
            assert result.returncode == 0, result.stderr
            assert len(result.stdout.splitlines()) == 7 and all(re.fullmatch('[0-9a-f]{64}', s) for s in result.stdout.splitlines()), result.stdout
            assert all(secret not in result.stderr for secret in ['npc-files-private', 'ordinary-private-key', 'Other owner', 'old private evidence']), result.stderr
            if flags:
                assert result.stderr.count('NPC attempt committed') == 7 and result.stderr.count('NPC connection committed') == 5, result.stderr
                assert re.search(r'NPC connection committed.*hops=3 cleanup-hop=0 ', result.stderr), result.stderr
                assert all('outcome=' + value in result.stderr for value in ['files-stolen', 'files-deleted', 'file-consequences', 'ignored', 'retained']), result.stderr
            else:
                assert not result.stderr, result.stderr
            outputs.append(result.stdout)
        assert outputs[0] == outputs[1], outputs
        vectors = json.loads((root / 'connection-vectors.json').read_text())
        assert len(vectors) == 142
        for index, vector in enumerate(vectors):
            expected = model(vector['input'])
            assert vector['actual'] == expected, (index, vector['input']['skill'], vector['actual'], expected)
        for phase in ['modem', 'pending-reopen', 'generated-deletion', 'generated-theft', 'recurring', 'recurring-restart']:
            result = subprocess.run([str(binary), str(data), str(base), str(root), phase, str(font)], capture_output=True, text=True, timeout=180)
            assert result.returncode == 0 and not result.stderr, result.stderr
        homes = [root / mode / name for mode in ['on', 'off']
                 for name in ['theft', 'deletion', 'custom', 'retained', 'named', 'birth', 'low-rank']]
        homes += [root / name for name in ['default-continuous', 'default-restarted', 'custom-continuous', 'custom-restarted']]

        def snapshot():
            return {p: (p.read_bytes(), p.stat().st_mtime_ns) for home in homes for p in home.rglob('*') if p.is_file()}

        before = snapshot()
        result = subprocess.run([str(binary), str(data), str(base), str(root), 'inspect', str(font)], capture_output=True, text=True, timeout=120)
        assert result.returncode == 0 and not result.stderr, result.stderr
        assert snapshot() == before, 'Changed-provider inspection wrote saved NPC effects'
    print('NPC routes/evidence match independent vectors; selected file attempts, rollback, logging equality and recurring saved file-page journeys passed')
