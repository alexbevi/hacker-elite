# SPDX-License-Identifier: GPL-3.0-or-later
"""Generated account-change jobs, actual transfers, paid UI and saved recurrence."""
import copy
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from account_change_generation import expected
from all_theft_journey import prepare
from catalog_fixture import write_json
from catalog_selection_fixture import translation_fixture
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def fixtures(root, base):
    prepare(root, base)
    for suffix in ("new", "defcon"):
        (root / f"graphics/worldmaplarge_mask_{suffix}.tif").write_bytes(tiff(1, 1, 3, bytes([255] * 3)))
    model = json.loads((base / 'manifest.json').read_text())
    source = behavior_script(base, 'missions.generate').read_text()
    marker = 'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end'
    assert source.count(marker) == 1
    source = source.replace(marker, 'initialize=function() return nil end')
    for name in ['account-parent', 'account-custom']:
        script = source
        if name == 'account-custom':
            start = script.index('local function account_change(')
            end = script.index('\nlocal function ', start)
            body = script[start:end]
            line = '    payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100'
            assert body.count(line) == 1
            body = body.replace(line, '    payment = 777; amount = 750')
            script = script[:start] + body + script[end:]
            script = script.replace('        local kind = mission_type(rank)',
                                    '        local kind = mission_type(rank); if not initial then kind = 7 end')
            script = script.replace('date + 720 * 60', 'date + 1800')
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.' + name
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['requires'].extend(feature for feature in model['requires'] if feature.startswith('mission-generation-v'))
        declaration = copy.deepcopy(model['behaviors']['missions.generate'])
        declaration['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'generate': declaration}
        pack['replacements'] = {'hacker-elite:missions.generate': 'generate'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(script)
    manifest, _ = translation_fixture(root / 'account-catalog', 'org.example.account-catalog',
        'hacker-elite', 'en', {'missions.account-change.description': 'Saved catalog account-change job'},
        ['missions.account-change.description'])
    manifest['dependencies'] = {'hacker-elite': model['version']}
    write_json(root / 'account-catalog/manifest.json', manifest)


def snapshot(home):
    return {str(p.relative_to(home)): (p.read_bytes(), p.stat().st_mtime_ns)
            for p in home.rglob('*') if p.is_file()}


def difference(left, right, path='world'):
    if type(left) is not type(right): return path + '.type'
    if isinstance(left, dict):
        if left.keys() != right.keys(): return path + '.keys'
        for key in left:
            if left[key] != right[key]: return difference(left[key], right[key], path + '.' + key)
    elif isinstance(left, list):
        if len(left) != len(right): return path + '.length'
        for index, value in enumerate(left):
            if value != right[index]: return difference(value, right[index], path + '.' + str(index))
    return path


def run(binary, data, base, root, scenario, mode, logging):
    home = root / (scenario + ('' if mode == 'journey' else '-' + mode) + '-profiles')
    before = snapshot(home) if mode != 'journey' else {}
    env = os.environ.copy()
    if logging: env['HE_ACCOUNT_TRACE'] = '1'
    else: env.pop('HE_ACCOUNT_TRACE', None)
    command = [binary, root, data, base, Path(__file__).parent / 'fixtures/calendar-fallback.ttf', scenario, mode]
    print(scenario, mode, "tracing="+str(logging), flush=True)
    result = subprocess.run(list(map(str, command)), capture_output=True, text=True, env=env, timeout=300)
    print(result.stdout, end='', flush=True)
    assert result.returncode == 0, (scenario, mode, result.stderr)
    for private in ['account-journey-private-key', 'Saved owner', 'Other owner', "NAME:'", "CODE:'"]:
        assert private not in result.stderr, (scenario, mode, private, result.stderr)
    records = result.stderr.count('Account-change investigation committed')
    assert records == (0 if not logging or mode == 'paid' else 1), result.stderr
    if mode != 'journey': assert snapshot(home) == before, 'Restart wrote checkpoint storage'
    return json.loads((root / (scenario + '-' + mode + '-result.json')).read_text())


if __name__ == '__main__':
    binary, data, base = (Path(p).resolve() for p in sys.argv[1:4])
    scenarios = ['account-change-default', 'account-change-custom']
    if '--scenario' in sys.argv: scenarios = [sys.argv[sys.argv.index('--scenario') + 1]]
    modes = ['journey', 'assigned', 'transferred', 'paid']
    if '--play-only' in sys.argv: modes = ['journey']
    with tempfile.TemporaryDirectory(prefix='he account-change UI ') as directory:
        outputs = []
        for logging in [False, True]:
            root = Path(directory) / ('logged' if logging else 'quiet'); root.mkdir()
            fixtures(root, base)
            complete = {}
            for scenario in scenarios:
                case = dict(seed=1, live=True, balances=[30000, 10001, 60000])
                for seed in range(1, 1000):
                    case['seed'] = seed
                    value = expected(case, 4000000000, set())
                    if value['offers'] and value['offers'][0]['from'] != value['offers'][0]['to']:
                        break
                else: raise AssertionError('No bounded native account-change vector')
                offer = value['offers'][0]
                write_json(root / (scenario + '.json'), dict(seed=seed, balances=case['balances'],
                    payment=777 if scenario.endswith('custom') else offer['payment'],
                    amount=750 if scenario.endswith('custom') else offer['amount'],
                    rng=value['seed'], **{'from': offer['from'], 'to': offer['to']}))
                for mode in modes:
                    result = run(binary, data, base, root, scenario, mode, logging)
                    if mode == 'journey': complete[scenario] = result
                    else: assert result == complete[scenario], (scenario, mode, 'Complete world/RNG/event order differs at ' + difference(result, complete[scenario]))
            outputs.append(complete)
        assert outputs[0] == outputs[1], 'Tracing changed account-change gameplay or RNG'
        scope = 'play-only' if '--play-only' in sys.argv else 'three saved UI boundaries'
        print('Generated account changes, ' + scope + ', recurrence and tracing equality passed')
