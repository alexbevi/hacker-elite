# SPDX-License-Identifier: GPL-3.0-or-later
"""Normal-world criminal preparation, authority and fresh-process restoration."""
import copy
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from criminal_world import fixtures as criminal_fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from session_startup import fixtures as startup_fixtures

binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
with tempfile.TemporaryDirectory(prefix='hacker élite criminal opening ') as directory:
    root = Path(directory)
    startup_fixtures(root, base)
    criminal_fixtures(root, base)
    model = json.loads((base/'manifest.json').read_text())
    folder = root/'no-legacy'
    manifest = gameplay_pack(folder)
    manifest['id'] = 'org.example.no-legacy'
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].extend(['mission-contact-facts-v2', 'optional-exports-v1'])
    declaration = copy.deepcopy(model['behaviors']['missions.contact-facts'])
    declaration['script'] = 'scripts/flow.lua'
    manifest['behaviors'] = {'facts': declaration}
    manifest['replacements'] = {'hacker-elite:missions.contact-facts': 'facts'}
    source = behavior_script(base, 'missions.contact-facts').read_text()
    original = 'convictions = function() return "None" end'
    assert original in source
    (folder/'scripts/flow.lua').write_text(source.replace(original,
        'convictions = function() error("Legacy history must stay deferred") end'))
    write_json(folder/'manifest.json', manifest)
    command = [str(binary), str(data), str(base), str(root)]
    for mode in ['prepare', 'restart']:
        before = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                  for home in root.glob('saved-*') for p in home.rglob('*') if p.is_file()}
        result = subprocess.run(command+[mode], capture_output=True, text=True, timeout=240)
        print(result.stdout, end='', flush=True)
        assert 'criminal-world-private-marker' not in result.stdout+result.stderr
        assert result.returncode == 0, (mode, result.returncode, result.stderr)
        if mode == 'restart':
            assert before == {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                              for home in root.glob('saved-*') for p in home.rglob('*') if p.is_file()}
