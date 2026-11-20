# SPDX-License-Identifier: GPL-3.0-or-later
"""Native command-page contracts and actual default/custom Desktop shutdowns."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack

if __name__ == '__main__':
    binary, data, base, font = [Path(p).resolve() for p in sys.argv[1:]]
    with tempfile.TemporaryDirectory(prefix='he console page é ') as directory:
        root = Path(directory)
        (root / 'ui').mkdir()
        fixtures(root / 'ui', base)
        shutil.copyfile(Path(__file__).parent / 'fixtures/console-native.json', root / 'console-native.json')
        folder = root / 'selected'
        manifest = gameplay_pack(folder)
        model = json.loads((base / 'manifest.json').read_text())
        manifest['requires'] += ['console-operations-v1']
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        declaration = copy.deepcopy(model['behaviors']['world.console'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'rule': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.console': 'rule'}
        write_json(folder / 'manifest.json', manifest)
        source = (base / 'scripts/console.lua').read_text()
        marker = 'if directory == "usr" then host.format_files()'
        assert source.count(marker) == 1
        (folder / 'scripts/flow.lua').write_text(source.replace(marker, 'if directory == "usr" then return false'))
        bad, _ = translation_fixture(root / 'bad-console', namespace='org.hackerelite.base', locale='en',
                                     messages={'remote.console.title': message('bad\nheader')}, replaces=['remote.console.title'])
        bad['dependencies'] = {'org.hackerelite.base': model['version']}
        write_json(root / 'bad-console/manifest.json', bad)
        result = subprocess.run([str(binary), str(data), str(base), str(root), str(font)], capture_output=True, text=True, timeout=220)
        assert result.returncode == 0, result.stderr
        assert not result.stderr, result.stderr
        print(result.stdout.strip())
