# SPDX-License-Identifier: GPL-3.0-or-later
"""Generated non-self investigations through Desktop and saved recurring boundaries."""
import copy
from contextlib import nullcontext
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from all_theft_journey import prepare
from account_change_journey import difference, snapshot
from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def fixtures(root, base):
    prepare(root, base)
    (root/'graphics/software/log.tif').write_bytes(tiff(20,15,3,bytes([30,60,90])*20*15))
    model = json.loads((base / 'manifest.json').read_text())
    generation = behavior_script(base, 'missions.generate').read_text()
    marker = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert generation.count(marker) == 1
    generation = generation.replace(marker, 'initialize=function() return nil end')
    start = generation.index('local function trace_hacker(')
    end = generation.index('\nlocal function hacked_news(', start)
    payment = '    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100'
    assert generation[start:end].count(payment) == 1
    changed = generation[:start] + generation[start:end].replace(payment, '    payment = 777') + generation[end:]
    reset = behavior_script(base, 'world.security-reset').read_text()
    assert reset.count('date + 480 * 60') == 1
    for name, target, feature, source in [
        ('trace-parent', 'missions.generate', 'mission-generation-v18', generation),
        ('trace-custom', 'missions.generate', 'mission-generation-v18', changed),
        ('trace-reset', 'world.security-reset', 'security-reset-v3', reset.replace('date + 480 * 60', 'date + 1800')),
        ('trace-recovery', 'tasks.log-undeleter', 'log-undeleter-v1', behavior_script(base, 'tasks.log-undeleter').read_text().replace('slot,60,0','slot,2,0')),
    ]:
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.' + name
        pack['dependencies'] = {'org.hackerelite.base': model['version']}
        pack['requires'].append(feature)
        declaration = copy.deepcopy(model['behaviors'][target])
        declaration['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'rule': declaration}
        pack['replacements'] = {'org.hackerelite.base:' + target: 'rule'}
        (folder / declaration['script']).write_text(source)
        write_json(folder / 'manifest.json', pack)
    key = 'missions.trace.description'
    pack, _ = translation_fixture(root / 'trace-catalog', 'org.example.trace-catalog',
        'org.hackerelite.base', 'en', {key: 'Saved catalog investigation'}, [key])
    pack['dependencies'] = {'org.hackerelite.base': model['version']}
    write_json(root / 'trace-catalog/manifest.json', pack)


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    scenarios = ['trace-user-default', 'trace-user-custom']
    if '--scenario' in sys.argv:
        scenarios = [sys.argv[sys.argv.index('--scenario') + 1]]
    modes = ['journey'] if '--play-only' in sys.argv else ['journey', 'assigned', 'queued', 'paid']
    retained = os.environ.get('HE_TRACE_USER_FIXTURE')
    with nullcontext(retained) if retained else tempfile.TemporaryDirectory(prefix='he trace-user UI ') as directory:
        root = Path(directory)
        root.mkdir(exist_ok=True)
        if not (root / 'trace-parent').exists():
            fixtures(root, base)
        env = os.environ.copy()
        env.setdefault('SDL_VIDEO_DRIVER', 'dummy')
        env.setdefault('SDL_RENDER_DRIVER', 'software')
        env.setdefault('SDL_AUDIO_DRIVER', 'dummy')
        for scenario in scenarios:
            expected = None
            for mode in modes:
                home = root / (scenario + ('' if mode == 'journey' else '-' + mode) + '-profiles')
                before = snapshot(home) if mode != 'journey' else {}
                print(scenario, mode, flush=True)
                result = subprocess.run([str(p) for p in [binary, root, data, base,
                    Path(__file__).parent / 'fixtures/calendar-fallback.ttf', scenario, mode]],
                    capture_output=True, text=True, env=env, timeout=300)
                print(result.stdout, end='', flush=True)
                assert result.returncode == 0, result.stderr
                assert 'trace-user-journey-private-key' not in result.stdout + result.stderr
                if mode != 'journey':
                    assert snapshot(home) == before, 'Trace restart changed checkpoint storage'
                value = json.loads((root / (scenario + '-' + mode + '-result.json')).read_text())
                if mode == 'journey':
                    expected = value
                else:
                    assert value == expected, (scenario, mode, difference(expected, value))
        print('Generated trace-user jobs, paid Desktop views and saved recurring continuation passed')
