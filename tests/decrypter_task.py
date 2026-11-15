# SPDX-License-Identifier: GPL-3.0-or-later
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from decrypter import fixtures as rule_fixtures
from desktop import fixtures
from tiff_probe import tiff

if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite decryption task ') as directory:
        root = Path(directory)
        fixtures(root, base)
        rule_fixtures(root, base)
        for name, width, height in [('userid', 220, 120), ('proceed', 80, 15),
                                    ('proceed_h', 80, 15), ('proceed_c', 80, 15)]:
            (root / f'graphics/{name}.tif').write_bytes(tiff(width, height, 3, bytes([30, 60, 90]) * width * height))
        (root / 'graphics/software/dec.tif').write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
        model = json.loads((base / 'manifest.json').read_text())
        manifest, _ = translation_fixture(root / 'bad-caption', namespace='org.hackerelite.base', locale='en',
            messages={'decrypter.ui.status.finished': message('\U0010ffff')}, replaces=['decrypter.ui.status.finished'])
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        write_json(root / 'bad-caption/manifest.json', manifest)
        for resume in [[], ['default'], ['custom']]:
            result = subprocess.run([str(binary), str(root), str(data), str(base),
                str(Path(__file__).parent / 'fixtures/calendar-fallback.ttf'), str(root), 'macos', *resume],
                cwd=root, capture_output=True, text=True, timeout=180)
            assert 'decrypter-private-marker' not in result.stdout + result.stderr
            assert 'decryption-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='')
            assert result.returncode == 0, result.stderr
