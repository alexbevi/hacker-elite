# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise paired in-game log edits with default and selected replacement rules."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def replacement(directory, base, edit, *, target='tasks.log-modifier'):
    source = behavior_script(base, target).read_text()
    manifest = gameplay_pack(directory)
    model = json.loads((base / 'manifest.json').read_text())
    behavior = model['behaviors'][target]
    behavior['script'] = 'scripts/flow.lua'
    manifest['requires'].extend(['log-modifier-v1', 'optional-exports-v1'])
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['behaviors'] = {'modifier': behavior}
    manifest['replacements'] = {'hacker-elite:' + target: 'modifier'}
    write_json(directory / 'manifest.json', manifest)
    (directory / behavior['script']).write_text(edit(source))


def deny_target(directory, base):
    replacement(directory, base, lambda _: 'return {target = function() return false end}',
                target='tasks.log-modifier-target')


if __name__ == '__main__':
    binary, data, base = (Path(path).resolve() for path in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='he log modifier ') as directory:
        root = Path(directory)
        invalid = root / 'invalid'
        replacement(invalid, base, lambda source: source.replace(
            'if not connected then return "disconnected" end', 'if not connected then return "apply" end')
            .replace('return visible and (phase == "target" or phase == "editing")', 'return true')
            .replace('local function retire(units)\n    return true', 'local function retire(units)\n    return false'))
        denied = root / 'denied'
        deny_target(denied, base)
        subprocess.run([binary, data, base, invalid, denied], check=True, timeout=90)
