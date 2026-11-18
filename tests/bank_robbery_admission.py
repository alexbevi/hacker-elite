# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent attempt-admission oracle and selected queue candidates."""
import copy
import itertools
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack

TARGET = 'org.hackerelite.base:bank.robbery-admission'


def invoke(binary, data, base, root, cases, replacement=None):
    write_json(root / 'cases.json', cases)
    command = [str(binary), str(data), str(base), str(root)]
    if replacement: command.append(str(replacement))
    result = subprocess.run(command, capture_output=True, text=True, timeout=120)
    assert result.returncode == 0 and not result.stdout and not result.stderr, result
    return json.loads((root / 'observed.json').read_text())


def oracle(test, facts):
    error = dict(outcome='error')
    if test.get('cancelled') or test.get('invalid_actor'): return error
    joined = [' '.join(facts[side]) for side in ['source', 'destination']]
    if any(len(key.encode()) > 127 for key in joined): return error
    if len(joined[0].encode()) > 63 or facts['links'] is None: return error
    if joined[0] in facts['links']: return dict(outcome='declined')
    if len(joined[1].encode()) > 63: return error
    if joined[1] not in facts['links'] or not facts['player']: return dict(outcome='declined')
    if not facts['queue'] or test.get('full_queue') or facts['now'] + 120 > 2**32-1: return error
    return dict(outcome='scheduled', date=facts['now'] + 120)


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he robbery admission ') as directory:
        root = Path(directory)
        cases = [dict(player=p, source_player=s, destination_player=d)
                 for p, s, d in itertools.product([False, True], repeat=3)]
        cases += [dict(amount=a) for a in [-(2**31), -1, 0, 1, 2**31-1]]
        cases += [dict(extra_player=True), dict(source_player=True, padded_source=True),
                  dict(source_bank='', source_account=''),
                  dict(padded_destination=True), dict(player=False, same_name=True),
                  dict(unknown_links=True), dict(unknown_world=True), dict(unknown_queue=True),
                  dict(full_queue=True), dict(full_queue=True, source_player=True),
                  dict(invalid_actor=True), dict(cancelled=True),
                  dict(now=2**32-121), dict(now=2**32-120), dict(now=2**32-1, source_player=True)]
        for length in [62, 63, 126, 127]:
            cases += [dict(source_bank='x'*length, source_account=''),
                      dict(destination_bank='x'*length, destination_account=''),
                      dict(source_player=True, destination_bank='x'*length, destination_account='')]
        for test, observation in zip(cases, invoke(binary, data, base, root, cases), strict=True):
            actual = {k: v for k, v in observation['result'].items() if k != 'failure'}
            assert actual == oracle(test, observation['facts']), (test, actual, observation['facts'])
        model = json.loads((base / 'manifest.json').read_text())
        def replacement(name, script, **changes):
            path = root / name; manifest = gameplay_pack(path); manifest['id'] = 'org.example.' + name
            manifest['dependencies'] = {'org.hackerelite.base': model['version']}
            manifest['requires'].append('bank-robbery-admission-v1')
            declaration = copy.deepcopy(model['behaviors']['bank.robbery-admission']); declaration.update(changes)
            declaration['script'] = 'scripts/admit.lua'; (path / declaration['script']).write_text(script)
            manifest['behaviors'] = {'admission': declaration}; manifest['replacements'] = {TARGET: 'admission'}
            write_json(path / 'manifest.json', manifest); return path
        custom = replacement('decline', 'local used=false;return {admit=function() assert(not used);used=true;return nil end}')
        assert [v['result'] for v in invoke(binary, data, base, root, [dict(unknown_links=True)]*2, custom)] == [dict(outcome='declined')]*2
        custom = replacement('choose', '''return {admit=function()
            assert(host.bank(0) ~= "" and host.account(0) ~= "" and host.amount() == -1)
            assert(not host.player_links_known() and not host.actor_player())
            host.schedule(host.now()+3)
            return nil
        end}''')
        chosen = invoke(binary, data, base, root, [dict(amount=-1, player=False, unknown_links=True)], custom)[0]
        assert chosen['result'] == dict(outcome='scheduled', date=chosen['facts']['now']+3)
        for name, body in [('late', 'host.schedule(host.now()+1);error("admission-private-rule")'),
                           ('twice', 'host.schedule(host.now()+1);host.schedule(host.now()+2)'),
                           ('zero', 'host.schedule(0)'), ('overflow', 'host.schedule(4294967296)'),
                           ('side', 'host.player_account(2)'), ('scope', 'host.bank(-1)'),
                           ('caught', 'pcall(function() host.schedule(0) end)'),
                           ('budget', 'while true do end')]:
            custom = replacement(name, 'return {admit=function() '+body+';return nil end}')
            assert invoke(binary, data, base, root, [{}], custom)[0]['result']['outcome'] == 'error', name
        custom = replacement('module', 'host.now();return {admit=function() return nil end}')
        assert invoke(binary, data, base, root, [{}], custom)[0]['result']['outcome'] == 'error'
        custom = replacement('host-limit', 'return {admit=function() host.schedule(host.now());return nil end}',
                             limits=dict(heap_bytes=1048576, instructions=100000, host_calls=1))
        assert invoke(binary, data, base, root, [{}], custom)[0]['result']['failure'] == 3
        custom = replacement('feature', 'return {admit=function() return nil end}')
        manifest = json.loads((custom / 'manifest.json').read_text())
        manifest['requires'].remove('bank-robbery-admission-v1'); write_json(custom / 'manifest.json', manifest)
        assert invoke(binary, data, base, root, [{}], custom)[0]['result']['outcome'] == 'error'
        print('Robbery admission order, exact membership, dates, private queue/codec, custom policy and failures passed')
