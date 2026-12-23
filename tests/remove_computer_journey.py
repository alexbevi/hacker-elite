# SPDX-License-Identifier: GPL-3.0-or-later
"""Generated paid mainframe shutdowns, earned voice access and saved recurrence."""
import copy
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from account_change_journey import snapshot, difference
from catalog_fixture import write_json
from fixtures.remove_computer_generation import expected
from gameplay_pack_fixture import behavior_script, gameplay_pack
from public_service_entry import prepare
from tiff_probe import tiff


def analyser_icons(root):
    for suffix in ('', '_h', '_c'):
        (root / f'graphics/software/play{suffix}.tif').write_bytes(tiff(15, 15, 3, bytes([50, 120, 130]) * 225))


def fixtures(root, base):
    prepare(root, base)
    (root / 'data/wordlist.txt').write_text('alpha beta gamma\n')
    (root / 'graphics/userid.tif').write_bytes(tiff(220, 120, 3, bytes([50, 120, 130]) * 220 * 120))
    analyser_icons(root)
    for suffix in ['new', 'defcon']:
        (root / f'graphics/worldmaplarge_mask_{suffix}.tif').write_bytes(tiff(1, 1, 3, bytes([255, 255, 255])))
    model = json.loads((base / 'manifest.json').read_text())
    native = behavior_script(base, 'missions.generate').read_text()
    marker = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert native.count(marker) == 1
    native = native.replace(marker, 'initialize=function() return nil end')
    for name in ['remove-parent', 'remove-custom']:
        folder = root / name
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'].append('mission-generation-v19')
        declaration = copy.deepcopy(model['behaviors']['missions.generate'])
        declaration['script'] = 'scripts/generate.lua'
        manifest['behaviors'] = {'generate': declaration}
        manifest['replacements'] = {'org.hackerelite.base:missions.generate': 'generate'}
        source = native
        if name == 'remove-custom':
            first = source.index('local function remove_computer(')
            last = source.index('\nlocal function ', first + 1)
            body = source[first:last]
            marker = '    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100'
            assert body.count(marker) == 1
            source = source[:first] + body.replace(marker, '    payment = 777') + source[last:]
            source = source.replace('        local kind = mission_type(rank)',
                                    '        local kind = mission_type(rank); if not initial then kind = 8 end')
            source = source.replace('date + 720 * 60', 'date + 1800')
            declaration = copy.deepcopy(model['behaviors']['world.console'])
            declaration['script'] = 'scripts/console.lua'
            manifest['requires'].append('console-operations-v1')
            manifest['behaviors']['console'] = declaration
            manifest['replacements']['org.hackerelite.base:world.console'] = 'console'
            console = behavior_script(base, 'world.console').read_text()
            marker = 'if directory == "usr" then host.format_files()'
            assert console.count(marker) == 1
            (folder / 'scripts/console.lua').write_text(console.replace(marker, 'if directory == "usr" then return false'))
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/generate.lua').write_text(source)


def run(binary, root, data, base, scenario, mode):
    home = root / (scenario + ('' if mode in ['probe', 'journey'] else '-' + mode) + '-profiles')
    before = snapshot(home) if mode not in ['probe', 'journey'] else None
    print(scenario, mode, flush=True)
    result = subprocess.run(list(map(str, [binary, root, data, base,
        Path(__file__).parent / 'fixtures/calendar-fallback.ttf', scenario, mode])),
        capture_output=True, text=True, timeout=420)
    print(result.stdout, end='', flush=True)
    assert result.returncode == 0, (scenario, mode, result.stderr)
    assert 'remove-journey-private-key' not in result.stdout + result.stderr
    if before is not None: assert before == snapshot(home), 'Restart rewrote the input checkpoint'
    if mode != 'probe': return json.loads((root / f'{scenario}-{mode}-result.json').read_text())


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    retained = os.environ.get('HE_REMOVE_FIXTURE')
    from contextlib import nullcontext
    with nullcontext(retained) if retained else tempfile.TemporaryDirectory(prefix='he paid mainframe ') as directory:
        root = Path(directory); root.mkdir(exist_ok=True)
        if not (root / 'remove-parent').exists(): fixtures(root, base)
        scenarios = ['remove-computer-default', 'remove-computer-custom']
        if '--scenario' in sys.argv: scenarios = [sys.argv[sys.argv.index('--scenario')+1]]
        modes = ['journey'] if '--play-only' in sys.argv else ['journey', 'assigned', 'offline', 'queued', 'paid']
        for scenario in scenarios:
            case = root / (scenario + '.json')
            shutil.rmtree(root / (scenario + '-profiles'), ignore_errors=True)
            write_json(case, {})
            run(binary, root, data, base, scenario, 'probe')
            before = json.loads((root / (scenario + '-before.json')).read_text())
            before['date'] += 3601
            for seed in range(1, 1000):
                value = expected(dict(seed=seed, rank=10), before)
                if value['offers'] and value['births'] and 1 <= len(value['births'][0]['files']) <= 12 and value['births'][0]['password']:
                    break
            else: raise AssertionError('No bounded native mainframe birth vector')
            offer = value['offers'][0]
            write_json(case, dict(seed=seed, payment=777 if scenario.endswith('custom') else offer['payment'],
                                 rng=value['seed'], target=offer['target']))
            shutil.rmtree(root / (scenario + '-profiles'))
            # Retained diagnostics may contain a previous run's copied checkpoints.
            for path in root.glob(scenario + '-*-profiles'): shutil.rmtree(path)
            for path in root.glob(scenario + '-*-output'): shutil.rmtree(path)
            complete = run(binary, root, data, base, scenario, 'journey')
            for mode in modes[1:]:
                resumed = run(binary, root, data, base, scenario, mode)
                assert complete == resumed, (scenario, mode, 'Saved world/RNG differs at ' + difference(complete, resumed))
        print('Selected paid mainframe journey checks passed')
