# SPDX-License-Identifier: GPL-3.0-or-later
"""ALL-deletion parent selection, live publication/admission and saved recurrence."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from all_deletion_generation import fixtures as child_fixtures
from all_theft_dispatch import resource_fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base, name):
    model = json.loads((base / 'manifest.json').read_text())
    native = behavior_script(base, 'missions.generate').read_text()
    marker = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert native.count(marker) == 1
    source = native.replace(marker, 'initialize=function() return nil end')
    for kind, script in {
        'generator': source,
        'parent-error': source.replace('host.all_deletion(employer, target)',
            'host.all_deletion(employer, target);error("generation-private-parent-body")'),
        'cadence-error': source.replace('return initial and date or date + 720 * 60', 'return initial and date or date'),
        'poison': 'local function fail()error("generation-private-replayed")end\nreturn {' +
            ','.join(key + '=fail' for key in model['behaviors']['missions.generate']['exports']) + '}',
    }.items():
        folder = root / kind; manifest = gameplay_pack(folder)
        manifest['id'] = 'org.example.deletion-dispatch'
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'].append('mission-generation-v24')
        rule = copy.deepcopy(model['behaviors']['missions.generate']); rule['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'generate': rule}
        manifest['replacements'] = {'org.hackerelite.base:missions.generate': 'generate'}
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/flow.lua').write_text(script)
    child_fixtures(root / 'children', base)
    for kind in ['custom', 'late']:
        script = root / 'children' / kind / 'scripts/generate.lua'
        script.write_text(script.read_text().replace('host.file_put(', 'host.file_resize(host.file_capacity()+3)\nhost.file_put(', 1))
    resource_fixtures(root, name)


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    cases = ['opening', 'opening-error', 'native', 'custom', 'large', 'protected', 'mainframe', 'lan',
             'same-company', 'offline', 'untargetable', 'child-error', 'child-budget', 'parent-error',
             'cadence-error', 'missing-mask', 'stale']
    if '--case' in sys.argv: cases = [sys.argv[sys.argv.index('--case') + 1]]
    with tempfile.TemporaryDirectory(prefix='hacker elite ALL deletion dispatch ') as directory:
        for name in cases:
            outputs = []
            for index, flags in enumerate([[], ['--logging']]):
                root = Path(directory) / (name + str(index)); root.mkdir(); fixtures(root, base, name)
                command = [str(binary), str(data), str(base), str(root), '--all-delete-dispatch', name]
                result = subprocess.run([*command, 'prepare', *flags], text=True, capture_output=True, timeout=90)
                assert result.returncode == 0, (name, result.stderr)
                assert not any(value in result.stderr for value in ['generation-private', 'all-theft-private-marker', 'ordinary-private-key']), result.stderr
                if flags and name not in ['same-company', 'offline', 'untargetable']:
                    assert 'ALL deletion generation candidate target=' in result.stderr, (name, result.stderr)
                outputs.append(result.stdout)
                if name in ['opening', 'native', 'custom', 'large', 'protected', 'mainframe', 'lan', 'missing-mask']:
                    restored = subprocess.run([*command, 'restore', *flags], text=True, capture_output=True, timeout=90)
                    assert restored.returncode == 0, (name, restored.stderr)
                    assert restored.stdout == result.stdout, (name, 'Saved continuation differs')
            assert outputs[0] == outputs[1], (name, 'Tracing changed deletion generation or recurrence')
    print(', '.join(cases) + ' ALL deletion dispatch scenarios passed')
