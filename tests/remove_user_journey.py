# SPDX-License-Identifier: GPL-3.0-or-later
"""Earn a type-10 claim through the Desktop, then reopen the recurring world."""
import argparse
from pathlib import Path
import json
import os
import subprocess
import tempfile

from gameplay_pack_fixture import behavior_script
from account_change_journey import difference, snapshot
from remove_computer_generation import pack
from tiff_probe import tiff
from trace_user_journey import fixtures as investigation_fixtures


def fixtures(root, base):
    investigation_fixtures(root, base)
    for suffix in ['new', 'defcon']:
        (root / f'graphics/worldmaplarge_mask_{suffix}.tif').write_bytes(tiff(1, 1, 3, bytes([255] * 3)))
    generation = behavior_script(base, 'missions.generate').read_text()
    first = generation.index('local function remove_user(')
    last = generation.index('\nlocal function computer_pool(', first)
    family = generation[first:last]
    rounding = '    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100'
    assert family.count(rounding) == 1 and generation.count('date + 720 * 60') == 1
    custom = generation[:first] + family.replace(rounding, '    payment = 777') + generation[last:]
    custom = custom.replace('date + 720 * 60', 'date + 360 * 60')
    manifest = json.loads((base / 'manifest.json').read_text())
    feature, = (item for item in manifest['requires'] if item.startswith('mission-generation-v'))
    pack(root, base, 'remove-user-custom', [('missions.generate', feature, custom)])


def run(binary, data, base, root, scenario, mode, *, private_text='remove-user-journey-private-key'):
    prefix = scenario if mode == 'journey' else f'{scenario}-{mode}'
    home = root / f'{prefix}-profiles'
    before = snapshot(home) if mode != 'journey' else None
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_RENDER_DRIVER='software', SDL_AUDIO_DRIVER='dummy')
    print(scenario, mode, flush=True)
    result = subprocess.run(list(map(str, [binary, root, data, base,
        Path(__file__).parent / 'fixtures/calendar-fallback.ttf', scenario, mode])), env=env,
        capture_output=True, text=True, timeout=300)
    print(result.stdout, end='', flush=True)
    assert result.returncode == 0, (scenario, mode, result.stderr)
    assert private_text not in result.stdout + result.stderr
    if before is not None:
        assert snapshot(home) == before, f'{scenario} replay changed its input checkpoint'
    return json.loads((root / f'{scenario}-{mode}-result.json').read_text())


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('binary', type=Path)
    parser.add_argument('data', type=Path)
    parser.add_argument('base', type=Path)
    parser.add_argument('--scenario', choices=['default', 'custom'])
    parser.add_argument('--play-only', action='store_true')
    args = parser.parse_args()
    binary, data, base = (path.resolve() for path in [args.binary, args.data, args.base])
    with tempfile.TemporaryDirectory(prefix='he earned removal ') as directory:
        root = Path(directory)
        fixtures(root, base)
        for variant in [args.scenario] if args.scenario else ['default', 'custom']:
            scenario = f'remove-user-{variant}'
            expected = run(binary, data, base, root, scenario, 'journey')
            if not args.play_only:
                for mode in ['assigned', 'arrest-pending', 'queued', 'paid']:
                    restored = run(binary, data, base, root, scenario, mode)
                    assert expected == restored, (scenario, mode, difference(expected, restored))
        print('Selected Remove User journey checks passed')
