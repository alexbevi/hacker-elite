# SPDX-License-Identifier: GPL-3.0-or-later
"""Earned fines through active tracing, Player account payment and saved mail."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from mission_journey import prepare


def fixtures(root, base):
    prepare(root, base)
    model = json.loads((base / 'manifest.json').read_text())
    for name, target, feature, source in [
        ('fine-no-offers', 'missions.generate', 'mission-generation-v17',
         'return {initialize=function()return nil end,generate=function()return nil end,'
         'next_deadline=function(d,initial)return initial and d or d+43200 end,'
         'computer_hacked=function()return "declined" end,money_transferred=function()return "declined" end,'
         'file_completed=function()return "declined" end}'),
        ('fine-custom', 'world.caught-response', 'caught-response-v3',
         (base / 'scripts/caught_response.lua').read_text().replace('host.fine(amount, due,', 'host.fine(777, due,')),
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
        write_json(folder / 'manifest.json', pack)
        (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
    with tempfile.TemporaryDirectory(prefix='he earned fine ') as directory:
        root = Path(directory)
        fixtures(root, base)
        prefix = 'fine-additional-' if '--additional' in sys.argv else 'fine-'
        scenarios = [prefix + 'default', prefix + 'custom']
        if '--scenario' in sys.argv:
            scenarios = [sys.argv[sys.argv.index('--scenario') + 1]]
        for scenario in scenarios:
            command = list(map(str, [binary, root, data, base, font, scenario]))
            home = root / (scenario + '-profiles')
            for mode in ['journey', 'restart']:
                snapshot = {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()} if home.exists() else {}
                result = subprocess.run([*command, mode], capture_output=True, text=True, timeout=300)
                print(result.stdout, end='', flush=True)
                assert 'fine-journey-private-key' not in result.stdout + result.stderr
                assert result.returncode == 0, (scenario, mode, result.stderr)
                if mode == 'restart':
                    assert snapshot == {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in home.iterdir() if p.is_file()}, 'Restart wrote profile storage'
            continuous = json.loads((root / (scenario + '-continuous.json')).read_text())
            resumed = json.loads((root / (scenario + '-resumed.json')).read_text())
            assert continuous == resumed, (scenario, 'Fine confirmation or daily state differs after restart')
        print(', '.join(scenarios) + ' earned fine, actual payment, saved confirmation UI and daily boundaries agree')
