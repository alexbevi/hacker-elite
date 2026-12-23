# SPDX-License-Identifier: GPL-3.0-or-later
"""Deferred typed account-change claims and checked bank investigation publication."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    mail = behavior_script(base, 'world.mail').read_text()
    generation = behavior_script(base, 'missions.generate').read_text()
    initial = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end,'
    assert generation.count(initial) == 1
    generation = generation.replace(initial, 'initialize=function() return nil end,')
    for name in ['default', 'custom', 'declined', 'omitted', 'query-error', 'late-error', 'caught-error', 'caught-late-error',
                 'legacy', 'admit-custom', 'contact-custom']:
        folder = root / ('claim-' + name)
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        pack['behaviors'], pack['replacements'] = {}, {}

        def replace(target, feature, source):
            key = 'rule' + str(len(pack['behaviors']))
            pack['requires'].append(feature)
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/' + key + '.lua'
            pack['behaviors'][key] = declaration
            pack['replacements']['org.hackerelite.base:' + target] = key
            (folder / declaration['script']).write_text(source)

        if name in ['custom', 'query-error', 'caught-error']:
            command = 'return "completed"' if name == 'custom' else 'error("claim-private-query")'
            replace('missions.account-change', 'account-change-mission-v1',
                    'return {evaluate=function() ' + command + ' end}')
        source = generation
        if name in ['declined', 'late-error', 'caught-late-error']:
            command = ('function() return "declined" end' if name == 'declined' else
                       'function(...) money_transferred(...); error("claim-private-factory") end')
            source = generation.replace('money_transferred=money_transferred,', 'money_transferred=' + command + ',')
        replace('missions.generate', 'mission-generation-v17', source)
        if name == 'caught-error':
            source = mail.replace('  process = function(event)\n',
                '  process = function(event)\n    if event == "recipient" then pcall(host.account_change_result, 0); return "processed" end\n', 1)
            replace('world.mail', 'world-mail-v13', source)
        if name in ['omitted', 'caught-late-error']:
            operation = '  if kind == 7 then host.transfer_consequence(index) end'
            assert mail.count(operation) == 1
            source = mail.replace(operation, '' if name == 'omitted' else
                                  '  if kind == 7 then pcall(host.transfer_consequence, index) end')
            replace('world.mail', 'world-mail-v13', source)
        if name == 'legacy':
            replace('world.mail', 'world-mail-v12', mail)
        if name == 'admit-custom':
            board = behavior_script(base, 'missions.board').read_text()
            assert board.count('host.pay(half,') == 1
            replace('missions.board', 'mission-board-v6', board.replace('host.pay(half,', 'host.pay(17,'))
        if name == 'contact-custom':
            contact = behavior_script(base, 'missions.contact').read_text()
            assert contact.count('payment = maximum') == 1
            replace('missions.contact', 'mission-contact-v2', contact.replace('payment = maximum', 'payment = payment + 222'))
        write_json(folder / 'manifest.json', pack)


def invoke(binary, data, base, root, mode):
    result = subprocess.run([str(binary), str(data), str(base), str(root), mode],
                            capture_output=True, text=True, timeout=300)
    assert result.returncode == 0, result.stderr
    for marker in ['mail-private-marker', 'claim-private-', 'private-bank-password-', "NAME:'", "CODE:'"]:
        assert marker not in result.stderr, result.stderr
    return result.stderr


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he account-change claims ') as directory:
        records = []
        for logging in [False, True]:
            root = Path(directory) / ('logged' if logging else 'quiet')
            root.mkdir()
            fixtures(root, base)
            stderr = invoke(binary, data, base, root, '--account-change-logged' if logging else '--account-change')
            if logging:
                assert stderr.count('Account-change investigation committed') == 14, stderr
                for line in stderr.splitlines():
                    if 'Account-change investigation committed' in line:
                        assert 'target=10.20.30.41' in line, line
                assert 'File-completion' not in stderr, stderr
            else:
                assert not stderr, stderr
            saved = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                     for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}
            assert saved
            assert not invoke(binary, data, base, root, '--account-change-restart')
            assert saved == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                            for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}
            records.append({p.name: p.read_bytes() for p in root.glob('*-continued.bin')})
        assert records[0] == records[1], 'Tracing changed account-change outcomes or RNG'
        print('Default/custom account-change claims, rewards, investigations, rollback and fresh-process equality passed')
