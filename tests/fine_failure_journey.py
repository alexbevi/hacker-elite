# SPDX-License-Identifier: GPL-3.0-or-later
"""Earned fines through expiry or abandonment, saved legal requests and terminal UI."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from fine_journey import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff


def prepare(root, base):
    fixtures(root, base)
    model = json.loads((base / 'manifest.json').read_text())
    # Live computer updates share the RNG with scheduled callbacks.
    isolated = root / 'fine-no-offers'
    manifest = json.loads((isolated / 'manifest.json').read_text())
    activity = copy.deepcopy(model['behaviors']['world.computer-activity'])
    activity.pop("imports", None)
    activity['script'] = 'scripts/activity.lua'
    manifest['requires'].append('computer-activity-v1')
    manifest['behaviors']['activity'] = activity
    manifest['replacements']['hacker-elite:world.computer-activity'] = 'activity'
    write_json(isolated / 'manifest.json', manifest)
    (isolated / activity['script']).write_text('return {update=function() return nil end}\n')

    # Opening and reading the abandonment panels must leave their game date fixed.
    clock = root / 'fine-presentation-clock'
    pack = gameplay_pack(clock)
    pack['id'] = 'org.example.fine-presentation-clock'
    pack['dependencies'] = {'hacker-elite': model['version']}
    pack['requires'].append('session-clock-v3')
    declaration = copy.deepcopy(model['behaviors']['session.clock'])
    declaration['script'] = 'scripts/flow.lua'
    pack['behaviors'] = {'clock': declaration}
    pack['replacements'] = {'hacker-elite:session.clock': 'clock'}
    write_json(clock / 'manifest.json', pack)
    native_clock = behavior_script(base, 'session.clock').read_text()
    (clock / declaration['script']).write_text(f"""
local native = (function()
{native_clock}
end)()
local function advance(speed, ...)
  if speed == 1 then return nil end
  return native.advance(speed, ...)
end
return {{advance = advance}}
""", encoding="utf-8")

    native = behavior_script(base, 'missions.fine-expiry').read_text()
    for name, source in (
        ('fine-expiry-custom', native.replace('24 * 60 * 60', '720 * 60')),
        ('fine-expiry-reselected', native.replace('24 * 60 * 60', '360 * 60').replace(
            'now > host.due(i)', 'now+86400>host.due(i)').replace(
            'return new_world and now or now + day', 'error("unpaid-fine-private-provider")')),
        ('fine-retired-expiry', 'error("unpaid-fine-private-provider")'),
    ):
        folder = root / name
        pack = gameplay_pack(folder)
        pack['id'] = 'org.example.' + name
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['requires'].extend(['fine-expiry-v2', 'fine-expiry-indices-v1'])
        declaration = copy.deepcopy(model['behaviors']['missions.fine-expiry'])
        declaration['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'rule': declaration}
        pack['replacements'] = {'hacker-elite:missions.fine-expiry': 'rule'}
        write_json(folder / 'manifest.json', pack)
        (folder / declaration['script']).write_text(source)
    folder = root / 'fine-abandon-custom'
    pack = gameplay_pack(folder)
    pack['id'] = 'org.example.fine-abandon-custom'
    pack['dependencies'] = {'hacker-elite': model['version']}
    pack['requires'].append('fine-failure-v1')
    declaration = copy.deepcopy(model['behaviors']['missions.fine-failure'])
    declaration['script'] = 'scripts/flow.lua'
    pack['behaviors'] = {'rule': declaration}
    pack['replacements'] = {'hacker-elite:missions.fine-failure': 'rule'}
    write_json(folder / 'manifest.json', pack)
    failure = behavior_script(base, 'missions.fine-failure').read_text()
    (folder / declaration['script']).write_text(failure.replace('now + 180 * 60', 'now + 181 * 60').replace(
        'now + 178 * 60', 'now + 179 * 60'))
    selected = root / 'fine-failure-reselected'
    gameplay_pack(selected)
    selected_pack = copy.deepcopy(pack)
    selected_pack['id'] = 'org.example.fine-failure-reselected'
    write_json(selected / 'manifest.json', selected_pack)
    (selected / 'scripts/flow.lua').write_text(failure.replace('now + 180 * 60', 'now + 183 * 60').replace(
        'now + 178 * 60', 'now + 181 * 60'))
    retired = root / 'fine-retired-failure'
    gameplay_pack(retired)
    retired_pack = copy.deepcopy(pack)
    retired_pack['id'] = 'org.example.fine-retired-failure'
    write_json(retired / 'manifest.json', retired_pack)
    (retired / 'scripts/flow.lua').write_text('error("unpaid-fine-private-provider")')
    for name, size in [('mainmenu/pi', 16), ('mainmenu/exitgame_c', 40),
                       *[(f'awards/award{i}', 16) for i in range(16)]]:
        for suffix in ('', '_h', '_c') if name == 'mainmenu/pi' else ('',):
            path = root / f'graphics/{name}{suffix}.tif'
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(tiff(size, size, 3, bytes((40, 100, 190)) * size * size))


def invoke(command):
    result = subprocess.run(list(map(str, command)), capture_output=True, text=True, timeout=300)
    assert all(secret not in result.stdout + result.stderr
               for secret in ['fine-journey-private-key', 'unpaid-fine-private-provider'])
    assert result.returncode == 0, (command[-3:], result.stderr)
    print(result.stdout, end='', flush=True)
    return result


if __name__ == '__main__':
    binary, seed, data, base = [Path(p).resolve() for p in sys.argv[1:5]]
    font = Path(__file__).parent.resolve() / 'fixtures/calendar-fallback.ttf'
    with tempfile.TemporaryDirectory(prefix='he earned fine failure ') as directory:
        root = Path(directory)
        prepare(root, base)
        abandon = '--abandon' in sys.argv
        family = 'abandon' if abandon else 'expiry'
        prefix = 'fine-additional-' if '--additional' in sys.argv else 'fine-'
        selection = 'reselected-' if '--reselected' in sys.argv else ''
        scenarios = [prefix + family + '-' + selection + provider for provider in ['default', 'custom']]
        if '--scenario' in sys.argv:
            scenarios = [sys.argv[sys.argv.index('--scenario') + 1]]
        for scenario in scenarios:
            invoke([seed, root, data, base, font, scenario, 'unpaid'])
            source = root / (scenario + '-profiles')
            protected = {p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                         for p in source.iterdir() if p.is_file()}
            for logging in ['off', 'on']:
                prefix = scenario + '-' + logging
                shutil.copytree(source, root / (prefix + '-continuous-profiles'))
                for phase in ['continuous', 'pending', 'warned', 'changed']:
                    if phase == 'changed':
                        # Preserve the pending slots before that run reaches terminal.
                        shutil.copytree(root / (prefix + '-pending-original'),
                                        root / (prefix + '-changed-profiles'))
                    if phase == 'pending':
                        shutil.copytree(root / (prefix + '-pending-profiles'),
                                        root / (prefix + '-pending-original'))
                    result = invoke([binary, root, data, base, font, scenario, phase, logging])
                    expected_expiry = int(logging == 'on' and phase == 'continuous' and not abandon)
                    assert result.stderr.count('Fine expiry published removed=1 legal-requests=2') == expected_expiry
                    assert result.stderr.count('Fine expiry committed id=') == expected_expiry
                    assert result.stderr.count('Fine abandonment published id=') == int(logging == 'on' and phase == 'continuous' and abandon)
                    if logging == 'off':
                        assert not any(line.startswith("[tracing ") for line in result.stderr.splitlines())
                results = {phase: json.loads((root / (prefix + '-' + phase + '-result.json')).read_text())
                           for phase in ['continuous', 'pending', 'warned', 'changed']}
                for phase in ['pending', 'warned', 'changed']:
                    for boundary in ['pending', 'warned', 'terminal']:
                        assert results[phase][boundary] == results['continuous'][boundary], (scenario, phase, boundary)
            quiet = json.loads((root / (scenario + '-off-continuous-result.json')).read_text())
            traced = json.loads((root / (scenario + '-on-continuous-result.json')).read_text())
            assert quiet == traced, ("Tracing changed earned fine consequences", [
                f"{phase}.{key}" for phase in quiet.keys() & traced.keys()
                for key in quiet[phase].keys() | traced[phase].keys()
                if quiet[phase].get(key) != traced[phase].get(key)
            ])
            assert protected == {p.name: (p.read_bytes(), p.stat().st_mtime_ns)
                                 for p in source.iterdir() if p.is_file()}, 'Expiry checks changed the earned source checkpoint'
        if '--capture' in sys.argv:
            output = Path(sys.argv[sys.argv.index('--capture') + 1])
            output.mkdir(parents=True, exist_ok=True)
            for image in root.glob('*.bmp'):
                shutil.copyfile(image, output / image.name)
        print(', '.join(scenarios) + ' earned fine failure, pending/warned restart, changed-provider and tracing comparison passed')
