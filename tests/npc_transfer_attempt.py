# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected NPC bank attempts, computer evidence and recurring saved balances."""
import copy
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

from archive_probe import archive
from catalog_fixture import write_json
from desktop import fixtures as desktop_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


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

    def late(target, export):
        source = (base / model['behaviors'][target]['script']).read_text()
        return ('local m=(function() ' + source + ' end)();local old=m.' + export +
                ';m.' + export + '=function(...)old(...);error("npc-transfer-private-marker")end;return m')

    rules = {
        'retained': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('return true', 'return false')),
        'skip': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('host.transfer()', '')),
        'forced': ('bank.transfer', 'bank-transfer-v1', 'return {evaluate=function()return "transferred" end}'),
        'refused': ('bank.transfer', 'bank-transfer-v1', 'return {evaluate=function()return "refused" end}'),
        'unsupported': ('bank.transfer', 'bank-transfer-v1', 'return {evaluate=function()return "unsupported" end}'),
        'attempt-late': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('return true', 'error("npc-transfer-private-marker")')),
        'transfer-late': ('bank.transfer', 'bank-transfer-v1', late('bank.transfer', 'evaluate')),
        'consequence-late': ('missions.generate', 'mission-generation-v16', late('missions.generate', 'money_transferred')),
        'double': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('host.transfer()', 'host.transfer();host.transfer()')),
        'module': ('missions.npc-attempt', 'npc-mission-attempt-v1', 'host.transfer();' + attempt),
    }
    for name, (target, feature, source) in rules.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.npc-transfer-' + name
        pack['requires'].append(feature)
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/rule.lua'
        pack['behaviors'] = {'rule': declaration}
        pack['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
        write_json(folder / 'manifest.json', pack)
        (folder / 'scripts/rule.lua').write_text(source)

    for name in ['order', 'conditional']:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.npc-transfer-' + name
        pack['requires'] += ['npc-mission-attempt-v1', 'bank-transfer-v1', 'mission-generation-v16']
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        rules = [('bank.transfer', late('bank.transfer', 'evaluate')),
                 ('missions.generate', late('missions.generate', 'money_transferred'))]
        if name == 'conditional':
            rules = [('missions.npc-attempt', attempt.replace('host.transfer()', 'if not host.transfer() then return true end')),
                     ('missions.generate', late('missions.generate', 'money_transferred'))]
        pack['behaviors'], pack['replacements'] = {}, {}
        for index, (target, source) in enumerate(rules):
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = f'scripts/rule{index}.lua'
            pack['behaviors'][f'rule{index}'] = declaration
            pack['replacements']['org.hackerelite.base:' + target] = f'rule{index}'
            (folder / declaration['script']).write_text(source)
        write_json(folder / 'manifest.json', pack)


if __name__ == '__main__':
    binary, data, base, font = (Path(p).resolve() for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='he NPC transfer é ') as directory:
        root = Path(directory)
        fixtures(root, base)

        def run(mode, logging=False):
            result = subprocess.run([str(binary), str(data), str(base), str(root), mode, str(font),
                                     *(['--logging'] if logging else [])], capture_output=True, text=True, timeout=300)
            assert result.returncode == 0, result.stderr
            assert all(value not in result.stderr for value in ['npc-transfer-private', 'private-bank-password', 'ordinary-private-key']), result.stderr
            return result

        logged, quiet = run('on', True), run('off')
        assert logged.stdout == quiet.stdout and not quiet.stderr
        assert len(quiet.stdout.splitlines()) == 8 and all(re.fullmatch('[0-9a-f]{64}', value) for value in quiet.stdout.splitlines())
        assert logged.stderr.count('NPC attempt committed') == 8, logged.stderr
        assert all('outcome=' + value in logged.stderr for value in ['money-transferred', 'transfer-refused', 'retained', 'money-consequences']), logged.stderr
        assert all('settlement=' + value in logged.stderr for value in ['transferred', 'refused', 'none']), logged.stderr
        assert not run('recurring').stderr and not run('restart').stderr
        assert not run('generated-uptake').stderr
        homes = [root / run / name for run in ['on', 'off']
                 for name in ['transferred', 'refused', 'self', 'player', 'retained', 'skip', 'forced', 'conditional']]
        homes += [root / name for name in ['default-continuous', 'default-restarted', 'refused-continuous', 'refused-restarted']]

        def snapshot():
            return {p: (p.read_bytes(), p.stat().st_mtime_ns) for home in homes for p in home.rglob('*') if p.is_file()}

        saved = snapshot()
        assert saved and not run('inspect').stderr and snapshot() == saved
    print('NPC settlement/consequence order, bank-target traces, rollback, diagnostic equality and recurring saved account-page journeys passed')
