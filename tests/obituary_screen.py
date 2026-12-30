# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import write_json
from gameplay_pack_fixture import gameplay_pack
from session_startup import fixtures as startup_fixtures
from registration import translation
from tiff_probe import tiff
from view_fixture import view_pack


def fixtures(root, base):
    startup_fixtures(root, base)
    for name, size in [('mainmenu/pi', 16), *[(f'awards/award{i}', 16) for i in range(16)]]:
        states = [('', (40, 100, 190))]
        if name == 'mainmenu/pi':
            states += [('_h', (80, 180, 230)), ('_c', (220, 140, 40))]
        for suffix, color in states:
            target = root / f'graphics/{name}{suffix}.tif'
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(tiff(size, size, 3, bytes(color) * (size * size)))
    model = json.loads((base / 'manifest.json').read_text())
    route = view_pack(root, model['version'], 'deferred-report', 'terminal-session-destination')
    (route / 'layout.lua').write_text("""return {handle = function(may_recover, retrying)
  if not may_recover or retrying then return "recoverable-report" end
  return "stay"
end}
""", encoding="utf-8")
    # All selected gameplay entry points would fail at module load. Frozen reports
    # must never activate them, including preparation of older incomplete worlds.
    target = root / 'failed-rules'
    manifest = gameplay_pack(target)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'] = [
        feature for feature in model['requires'] if feature not in ('views-v1', 'desktop-forms-v1')
    ]
    manifest['behaviors'] = copy.deepcopy(model['behaviors'])
    manifest['replacements'] = {'hacker-elite:' + key: key for key in manifest['behaviors']}
    for behavior in manifest['behaviors'].values():
        behavior['script'] = 'scripts/flow.lua'
        behavior.pop('imports', None)
    (target / 'scripts/flow.lua').write_text('error("private-terminal-rule-must-not-run")')
    write_json(target / 'manifest.json', manifest)
    translation(root / 'bad-text', {'session.mail.welcome.subject': '\U0010ffff'}, 'en')
    translation(root / 'report-text', {'obituary.return.tooltip': 'Return from frozen report'}, 'en')


if __name__ == '__main__':
    contract, data, base = [str(Path(value).resolve()) for value in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix='hacker élite obituary ') as folder:
        root = Path(folder)
        fixtures(root, Path(base))
        tests = Path(__file__).parent
        for script in ("makers.lua", "report.lua", "standalone_forms.lua"):
            shutil.copyfile(tests / "lua/scenarios" / script, root / script)
        for pack in ("afterword", "short-report", "standalone-forms"):
            shutil.copytree(tests / "fixtures/view-packs" / pack, root / pack)
        result = subprocess.run([contract, str(root), data, base,
            str(Path(__file__).parent.resolve() / 'fixtures/calendar-fallback.ttf')],
            capture_output=True, text=True, cwd=root, timeout=90, env=os.environ.copy())
        assert 'terminal-private-key' not in result.stdout + result.stderr
        assert 'private-terminal-rule-must-not-run' not in result.stdout + result.stderr
        print(result.stdout, end='')
        if result.returncode:
            raise RuntimeError(result.stderr)
