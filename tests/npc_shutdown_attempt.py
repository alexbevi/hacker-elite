# SPDX-License-Identifier: GPL-3.0-or-later
"""NPC shutdown publication, saved recurrence and existing offline presentation."""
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
    connection = behavior_script(base, 'world.npc-connection').read_text()
    assert connection.count('host.bank(bank)') == 1
    rules = {
        'retained': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('return true', 'return false')),
        'omitted': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('host.shutdown()', '')),
        'no-route': ('missions.npc-attempt', 'npc-mission-attempt-v1', 'return {attempt=function()host.shutdown();return true end}'),
        'late': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('return true', 'error("npc-shutdown-private")')),
        'double': ('missions.npc-attempt', 'npc-mission-attempt-v1', attempt.replace('host.shutdown()', 'host.shutdown();host.shutdown()')),
        'module': ('missions.npc-attempt', 'npc-mission-attempt-v1', 'host.shutdown();' + attempt),
        'wrong-kind': ('missions.npc-attempt', 'npc-mission-attempt-v1', 'return {attempt=function()host.shutdown();return true end}'),
        'modem-bank': ('world.npc-connection', 'npc-connection-v2', connection.replace(
            'host.bank(bank)', 'host.bank(host.route_count() - 1)')),
        'connection-late': ('world.npc-connection', 'npc-connection-v2', connection.replace('host.disconnect()', 'error("npc-shutdown-private")')),
    }
    for name, (target, feature, source) in rules.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.npc-shutdown-' + name
        pack['requires'].append(feature)
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/rule.lua'
        pack['behaviors'] = {'rule': declaration}
        pack['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
        write_json(folder / 'manifest.json', pack)
        (folder / 'scripts/rule.lua').write_text(source)

    folder = root / 'recovery-news'
    pack = gameplay_pack(folder)
    pack['id'] = 'org.example.shutdown-recovery'
    pack['requires'].append('computer-destruction-news-v1')
    pack['dependencies'] = {'org.hackerelite.base': model['version']}
    declaration = copy.deepcopy(model['behaviors']['world.computer-destruction-news'])
    declaration['script'] = 'scripts/rule.lua'
    pack['behaviors'] = {'rule': declaration}
    pack['replacements'] = {'org.hackerelite.base:world.computer-destruction-news': 'rule'}
    write_json(folder / 'manifest.json', pack)
    (folder / 'scripts/rule.lua').write_text('return {create=function() host.random(0,2);host.news(5,"org.example.shutdown-recovery:headline","org.example.shutdown-recovery:details");return nil end}')
    write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': {'headline': 'Selected recovery', 'details': 'Selected recovery details'}})


if __name__ == '__main__':
    binary, data, base, font = (Path(p).resolve() for p in sys.argv[1:5])
    with tempfile.TemporaryDirectory(prefix='he NPC shutdown é ') as directory:
        root = Path(directory)
        fixtures(root, base)

        def run(mode, logging=False):
            result = subprocess.run([str(binary), str(data), str(base), str(root), mode, str(font),
                                     *(['--logging'] if logging else [])], capture_output=True, text=True, timeout=240)
            assert result.returncode == 0, result.stderr
            assert all(value not in result.stderr for value in ['npc-shutdown-private', 'Private display decoy', 'ordinary-private-key']), result.stderr
            return result

        if '--recovery-connected' in sys.argv[5:]:
            assert not run('recovery-connected').stderr
            sys.exit(0)
        logged, quiet = run('on', True), run('off')
        assert logged.stdout == quiet.stdout and not quiet.stderr
        assert len(quiet.stdout.splitlines()) == 6 and all(re.fullmatch('[0-9a-f]{64}', value) for value in quiet.stdout.splitlines())
        assert logged.stderr.count('NPC attempt committed') == 6, logged.stderr
        assert logged.stderr.count('NPC shutdown committed') == 5, logged.stderr
        assert 'was-running=0 changed=0' in logged.stderr and 'was-running=1 changed=1' in logged.stderr
        assert 'outcome=computer-stopped' in logged.stderr and 'outcome=retained' in logged.stderr
        assert not run('recurring').stderr and not run('restart').stderr
        assert not run('generated-uptake').stderr
        homes = [root / run / name for run in ['on', 'off']
                 for name in ['stopped', 'already', 'retained', 'omitted', 'no-route', 'connected']]

        def snapshot():
            return {p: (p.read_bytes(), p.stat().st_mtime_ns) for home in homes for p in home.rglob('*') if p.is_file()}

        saved = snapshot()
        assert saved and not run('inspect').stderr and snapshot() == saved
        run('ui')
        run('custom-ui')
        run('recovery')
        run('recovery-restart')
        run('recovery-ui')
        run('custom-recovery-ui')
        run('recovery-connected')
        run('modem')
    print('NPC shutdown target/publication, authentication, rollback, diagnostic equality, recurring restarts and offline UI passed')
