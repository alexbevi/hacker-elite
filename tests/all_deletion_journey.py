# SPDX-License-Identifier: GPL-3.0-or-later
"""Paid ALL deletion, security-produced news and saved Desktop continuation."""
import copy
import json
from pathlib import Path
import shutil
import sys
import tempfile
from gameplay_pack_fixture import behavior_script
from all_theft_journey import model, prepare, run
from catalog_fixture import write_json


def fixtures(root, base):
    prepare(root, base)
    manifest = json.loads((root / 'theft-custom/manifest.json').read_text())
    native = json.loads((base / 'manifest.json').read_text())
    declaration = copy.deepcopy(native['behaviors']['missions.all-deletion-generation'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['requires'].remove('all-theft-generation-v1')
    manifest['requires'].append('all-deletion-generation-v1')
    manifest['behaviors'] = {'rule': declaration}
    manifest['replacements'] = {'org.hackerelite.base:missions.all-deletion-generation': 'rule'}
    source = behavior_script(base, 'missions.all-deletion-generation').read_text()
    start = source.index('local function all_deletion(')
    end = source.index('\nreturn {', start)
    body = source[start:end]
    for old, new in [
        ('payment = payment < 0 and -((-payment) // 100) * 100 or (payment // 100) * 100', 'payment = 777'),
        ('local count = truncate(normal(10.0, 5.0))', 'local count = truncate(normal(10.0, 5.0)); count = 2'),
    ]:
        assert body.count(old) == 1
        body = body.replace(old, new)
    write_json(root / 'theft-custom/manifest.json', manifest)
    (root / 'theft-custom/scripts/flow.lua').write_text(source[:start] + body + source[end:])


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
    with tempfile.TemporaryDirectory(prefix='he paid ALL deletion ') as directory:
        root = Path(directory)
        fixtures(root, base)
        scenarios = ['all-deletion-captured-default', 'all-deletion-captured-custom',
                     'all-deletion-birth-default', 'all-deletion-birth-custom']
        if '--mainframe' in sys.argv:
            scenarios = ['all-deletion-mainframe-default', 'all-deletion-mainframe-custom']
        if '--lan' in sys.argv:
            scenarios = ['all-deletion-lan-default', 'all-deletion-lan-custom']
        if '--scenario' in sys.argv:
            scenarios = [sys.argv[sys.argv.index('--scenario') + 1]]
        for scenario in scenarios:
            birth, custom = '-birth-' in scenario, scenario.endswith('custom')
            mainframe = '-mainframe-' in scenario
            lan = '-lan-' in scenario
            setup = dict(birth=birth, mainframe=mainframe, lan=lan)
            case = root / (scenario + '.json')
            command = list(map(str, [binary, root, data, base, font, scenario]))
            write_json(case, setup)
            run(command, 'probe', root)
            before = json.loads((root / (scenario + '-before.json')).read_text())
            rank = before['ratings']['uplink']
            max_files = 20 if mainframe else 15
            # Keep a different reset password in the custom mainframe case.
            seeds = [1323] if mainframe and custom else range(1, 20000)
            for seed in seeds:
                value = model(seed, before, birth, deletion=True)
                if value and value['accept'] <= rank and 5 <= len(value['files']) <= max_files:
                    break
            else:
                raise AssertionError('No bounded native ALL deletion vector')
            value = model(seed, before, birth, custom, deletion=True)
            write_json(case, dict(setup, seed=seed, payment=value['payment'], rng=value['seed'], target=value['target']))
            home = root / (scenario + '-profiles')
            shutil.rmtree(home)
            run(command, 'journey', root)
            snapshot = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}
            run(command, 'restart', root)
            assert snapshot == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}, 'Restart wrote storage'
            continuous = json.loads((root / (scenario + '-continuous.json')).read_text())
            resumed = json.loads((root / (scenario + '-resumed.json')).read_text())
            assert continuous == resumed, (scenario, 'Deletion news, paid state or recurring world differs after restart')
        print(', '.join(scenarios) + ' real deletions, pending-news restart, paid UI and two recurring boundaries agree')
