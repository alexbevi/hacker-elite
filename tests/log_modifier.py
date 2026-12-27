# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise paired in-game log edits with default and selected replacement rules."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def replacement(directory, base, edit, *, legacy=False):
    source = behavior_script(base, 'tasks.log-modifier').read_text()
    manifest = gameplay_pack(directory)
    model = json.loads((base / 'manifest.json').read_text())
    behavior = model['behaviors']['tasks.log-modifier']
    behavior['script'] = 'scripts/flow.lua'
    manifest['requires'].append('log-modifier-v1')
    if legacy:
        behavior['exports'].pop('retire')
        source = source.replace(', retire=retire', '')
    else:
        manifest['requires'].append('optional-exports-v1')
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['behaviors'] = {'modifier': behavior}
    manifest['replacements'] = {'hacker-elite:tasks.log-modifier': 'modifier'}
    write_json(directory / 'manifest.json', manifest)
    (directory / behavior['script']).write_text(edit(source))


if __name__ == '__main__':
    binary, data, base = (Path(path).resolve() for path in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix='he log modifier ') as directory:
        root = Path(directory)
        custom, invalid = root / 'custom', root / 'invalid'
        replacement(custom, base, lambda source: source.replace('return 50', 'return 2'))
        replacement(invalid, base, lambda source: source.replace(
            'if not connected then return "disconnected" end', 'if not connected then return "apply" end'))
        subprocess.run([binary, data, base, custom, invalid], check=True, timeout=90)
