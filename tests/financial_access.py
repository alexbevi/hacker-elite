# SPDX-License-Identifier: GPL-3.0-or-later
"""Selected customer access and account identity, independent of the page controller."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack


def fixtures(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    default = behavior_script(base, 'world.authentication').read_text()
    for name, body in {'allow': 'true', 'deny': 'false', 'error': 'error("bank-access-private-marker")'}.items():
        source = default.replace('local threshold\n', f'if operation == "bank.account.read" or operation == "bank.statement.read" then return {body} end\n        local threshold\n')
        write_pack(root / name, model, source)
    for name, operation in {'statement-only': 'bank.statement.read', 'account-only': 'bank.account.read'}.items():
        source = default.replace('local threshold\n', f'if operation == "bank.account.read" or operation == "bank.statement.read" then return operation == "{operation}" end\n        local threshold\n')
        write_pack(root / name, model, source)
    source = default.replace('host.grant(name, security)', 'host.grant("No account", security)')
    write_pack(root / 'alias', model, source)


def write_pack(folder, model, source):
    manifest = gameplay_pack(folder)
    manifest['dependencies'] = {'org.hackerelite.base': model['version']}
    manifest['requires'].append('world-authentication-v10')
    declaration = copy.deepcopy(model['behaviors']['world.authentication'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'authentication': declaration}
    manifest['replacements'] = {'org.hackerelite.base:world.authentication': 'authentication'}
    write_json(folder / 'manifest.json', manifest)
    (folder / 'scripts/flow.lua').write_text(source)


if __name__ == '__main__':
    binary, data, base = [Path(arg).resolve() for arg in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite bank access ') as temporary:
        root = Path(temporary)
        fixtures(root, base)
        command = [str(binary), str(data), str(base), str(root)]
        for suffix in [[], ['restart']]:
            before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns) for home in root.glob('*persisted') for p in home.glob('*') if p.is_file()}
            result = subprocess.run([*command, *suffix], capture_output=True, text=True, timeout=90)
            assert 'bank-access-private-marker' not in result.stdout + result.stderr
            print(result.stdout, end='', flush=True)
            assert result.returncode == 0, result.stderr
            if suffix:
                assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns) for home in root.glob('*persisted') for p in home.glob('*') if p.is_file()}, 'Account inspection wrote profile files'
