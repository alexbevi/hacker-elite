# SPDX-License-Identifier: GPL-3.0-or-later
"""Criminal search/edit presentation and disconnected saved captions."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile
from catalog_fixture import message, write_json
from criminal_entry import entry_assets
from desktop import fixtures
from gameplay_pack_fixture import gameplay_pack
from tiff_probe import tiff


def packs(root, base):
    model = json.loads((base/'manifest.json').read_text())
    for name in ['custom', 'bad-result']:
        folder = root/name
        m = gameplay_pack(folder)
        m['dependencies'] = {'org.hackerelite.base': model['version']}
        m['requires'].append('criminal-edit-v1')
        d = copy.deepcopy(model['behaviors']['records.criminal-edit'])
        d['script'] = 'scripts/edit.lua'
        m['behaviors'] = {'edit': d}
        m['replacements'] = {'org.hackerelite.base:records.criminal-edit': 'edit'}
        value = '"Lua é:"..c' if name == 'custom' else 'string.char(244,143,191,191)'
        (folder/'scripts/edit.lua').write_text(
            'return {can_edit=function(s)return true end,change=function(a,s,p,k,h,c) '
            'host.publish("allowed",true,'+value+');return nil end}')
        if name == 'custom':
            m['requires'] += ['translations-v1', 'criminal-arrest-v1']
            arrest = copy.deepcopy(model['behaviors']['records.criminal-arrest'])
            arrest['script'] = 'scripts/arrest.lua'
            m['behaviors']['arrest'] = arrest
            m['replacements']['org.hackerelite.base:records.criminal-arrest'] = 'arrest'
            (folder/'scripts/arrest.lua').write_text(
                'return {visible=function() return true end, authorise=function() '
                'host.schedule(900,780);return "allowed" end}')
            m['translations'] = [{'namespace': 'org.hackerelite.base', 'locale': 'en',
                'path': 'locales/text.json', 'replaces': ['remote.criminal.record.history']}]
            write_json(folder/'locales/text.json', {'format_version': 1, 'locale': 'en',
                'messages': {'remote.criminal.record.history': message('History é')}})
        write_json(folder/'manifest.json', m)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite criminal page ') as directory:
        root = Path(directory)
        fixtures(root, base)
        entry_assets(root)
        (root/'graphics/software/go.tif').write_bytes(tiff(20,15,3,bytes([30,60,90])*20*15))
        with zipfile.ZipFile(root/'graphics.dat') as archive:
            theme = archive.read('graphics/theme.txt').decode()
        (root/'graphics/theme.txt').write_text(theme+'\nMenuText 1 1 1\nTextBorder 1 1 1\n')
        packs(root, base)
        (root/'graphics/photos').mkdir()
        (root/'graphics/photos/image0.tif').write_bytes(tiff(128,160,3,bytes([40,90,130])*128*160))
        command = [str(binary), str(root), str(data), str(base),
                   str(Path(__file__).parent/'fixtures/calendar-fallback.ttf')]
        before = {}
        phases = [('prepare', []), ('restart', [])]
        if '--retail' in sys.argv:
            phases.append(('restart', [str(Path(sys.argv[sys.argv.index('--retail')+1]).resolve(strict=True))]))
        for mode, assets in phases:
            result = subprocess.run(command+[mode, *assets], capture_output=True, text=True, timeout=150)
            print(result.stdout, end='', flush=True)
            assert result.returncode == 0, (mode, result.returncode, result.stderr)
            saved = {str(p.relative_to(root)): (p.read_bytes(), p.stat().st_mtime_ns)
                     for home in root.glob('*-profiles') for p in home.rglob('*') if p.is_file()}
            if mode == 'restart':
                assert before == saved, 'Criminal view restoration wrote storage'
            before = saved
        if '--capture' in sys.argv:
            out = Path(sys.argv[sys.argv.index('--capture')+1])
            out.mkdir(parents=True, exist_ok=True)
            for p in root.glob('*.bmp'):
                shutil.copyfile(p, out/p.name)
