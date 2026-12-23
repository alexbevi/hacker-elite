# SPDX-License-Identifier: GPL-3.0-or-later
"""Due legal events publish complete world candidates through checked ownership."""
from pathlib import Path
import copy
import json
import subprocess
import sys
import tempfile
from person_legal import packs
from session_startup import fixtures
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack

if __name__ == '__main__':
    binary, data, base = [Path(p).resolve() for p in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='he scheduled legal ') as directory:
        root = Path(directory)
        fixtures(root, base)
        packs(root, base)
        model = json.loads((base / 'manifest.json').read_text())
        folder = root / 'late-description'
        manifest = gameplay_pack(folder)
        manifest['dependencies'] = {'org.hackerelite.base': model['version']}
        manifest['requires'].append('world-security-v10')
        declaration = copy.deepcopy(model['behaviors']['world.security'])
        declaration['script'] = 'scripts/flow.lua'
        manifest['behaviors'] = {'security': declaration}
        manifest['replacements'] = {'org.hackerelite.base:world.security': 'security'}
        write_json(folder / 'manifest.json', manifest)
        source = behavior_script(base, 'world.security').read_text().replace(
            'local function describe(address, bank)',
            'local function describe(address, bank)\n'
            '    if host.has_computer() and host.computer_type()==16 then error("legal-private-marker") end', 1)
        (folder / 'scripts/flow.lua').write_text(source)
        for suffix in [[], ['restart']]:
            result = subprocess.run([str(binary), str(root), str(data), str(base), *suffix],
                                    capture_output=True, text=True, cwd=root, timeout=210)
            assert all(secret not in result.stdout + result.stderr
                       for secret in ['scheduled-legal-private-key', 'legal-private-marker'])
            print(result.stdout, end='')
            if result.returncode:
                raise RuntimeError(result.stderr)
