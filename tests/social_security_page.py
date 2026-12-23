# SPDX-License-Identifier: GPL-3.0-or-later
"""Social record screens, earned Proxy access and fresh-process field restoration."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

from academic_page import packs as academic_packs
from catalog_fixture import write_json
from desktop import fixtures
from tiff_probe import tiff


def packs(root, base):
    # The captured people/academic phase remains a separate selected initializer.
    academic_packs(root, base)
    model = json.loads((base / 'manifest.json').read_text())
    for name in ['world', 'world-proxy', 'world-custom', 'world-photo']:
        folder = root / name
        manifest = json.loads((folder / 'manifest.json').read_text())
        manifest['id'] = 'org.example.social.' + name
        manifest['requires'].append('social-security-record-v1')
        declaration = copy.deepcopy(model['behaviors']['records.social-security'])
        declaration['script'] = 'scripts/social-records.lua'
        manifest['behaviors']['social-records'] = declaration
        manifest['replacements']['hacker-elite:records.social-security'] = 'social-records'
        write_json(folder / 'manifest.json', manifest)
        (folder / 'scripts/social-records.lua').write_text('''local function fields(n,number)
host.field('Name',n);host.field('Social Security',number);host.field('D.O.B','1 - 2 - 1980')
host.field('Marital Status','Single');host.field('Personal Status','Employed');host.field('Extra','Preserve');return nil
end
return {generate=function(n,a)return fields(n,n=='Ada Example' and '100' or '200')end,
registered=function(n)return fields(n,'150')end}''')
        address = '77.8.9.11' if name == 'world-custom' else '653.76.235.432'
        owner = 'Lua Institute' if name == 'world-custom' else 'Government'
        title = 'Lua Social Store' if name == 'world-custom' else 'International Social Security Database'
        proxy = f"host.system('{address}',1,1,true)" if name in ['world-proxy', 'world-custom'] else ''
        social = f'''host.world()
host.computer('{address}','{title}','{owner}',text,text,200,80,true,1,false,0,15,5,120,true,true)
{proxy}
host.system('{address}',4,1,true)
for _,a in ipairs({{{{'admin','code',1}},{{'readwrite','rw',2}},{{'readonly','ro',4}}}}) do
 host.account('{address}',a[1],a[2],a[3]);host.account_field('{address}',a[1],'Social Security','-1')
end
host.social('{address}')
for i=0,host.person_count()-1 do host.social_record(host.person_id(i),'Social Security') end
host.social_registered_record('Name');return nil'''
        source = (folder / 'scripts/flow.lua').read_text()
        assert source.count('social_security=function(n) host.world();return nil end') == 1
        (folder / 'scripts/flow.lua').write_text(source.replace('social_security=function(n) host.world();return nil end',
                                                               'social_security=function(n) ' + social + ' end'))
    for name in ['readonly', 'custom', 'permission-error']:
        folder = root / name
        manifest = json.loads((folder / 'manifest.json').read_text())
        manifest['id'] = 'org.example.social.' + name
        if name != 'readonly':
            manifest['requires'].remove('academic-access-v1')
            manifest['requires'].append('social-security-access-v1')
            del manifest['replacements']['hacker-elite:records.academic-access']
            manifest['replacements']['hacker-elite:records.social-security-access'] = 'access'
            (folder / 'scripts/access.lua').write_text((folder / 'scripts/access.lua').read_text().replace('academic-ui-private-marker', 'social-ui-private-marker'))
        write_json(folder / 'manifest.json', manifest)
    for name in ['bad-record', 'bad-result']:
        folder = root / name
        for file in [folder / 'manifest.json', folder / 'locales/en.json']:
            file.write_text(file.read_text().replace('remote.academic.', 'remote.social-security.'))


def database_fixtures(root, base):
    fixtures(root, base)
    packs(root, base)
    with zipfile.ZipFile(root / 'graphics.dat') as archive:
        theme = archive.read('graphics/theme.txt').decode()
    (root / 'graphics/theme.txt').write_text(theme + '\nMenuText 1 1 1\nTextBorder 1 1 1\n')
    for name,w,h in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15),('software/go',20,15)]:
        (root / f'graphics/{name}.tif').write_bytes(tiff(w,h,3,bytes([30,60,90])*w*h))
    (root / 'graphics/photos').mkdir()
    for i in range(3): (root / f'graphics/photos/image{i}.tif').write_bytes(tiff(128,160,3,bytes([40+i*60,50,100])*128*160))


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite social UI ') as directory:
        root = Path(directory)
        database_fixtures(root, base)
        font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
        command = [str(binary),str(root),str(data),str(base),str(font)]
        result = subprocess.run(command,capture_output=True,text=True,timeout=240)
        print(result.stdout,end='',flush=True)
        assert 'social-ui-private-marker' not in result.stdout+result.stderr
        assert result.returncode==0,result.stderr
        before = {p:(p.read_bytes(),p.stat().st_mtime_ns)
                  for name in ['default-profiles','custom-profiles'] for p in (root/name).rglob('*') if p.is_file()}
        retail = ['windows-linux',str(Path(sys.argv[sys.argv.index('--retail')+1]).resolve(strict=True))] if '--retail' in sys.argv else []
        for assets in [[],retail] if retail else [[]]:
            result = subprocess.run(command+['restart',*assets],capture_output=True,text=True,timeout=120)
            print(result.stdout,end='',flush=True);assert result.returncode==0,result.stderr
            after = {p:(p.read_bytes(),p.stat().st_mtime_ns)
                     for name in ['default-profiles','custom-profiles'] for p in (root/name).rglob('*') if p.is_file()}
            assert after==before,'Social UI restoration wrote storage'
        if '--capture' in sys.argv:
            out=Path(sys.argv[sys.argv.index('--capture')+1]);out.mkdir(parents=True,exist_ok=True)
            for p in root.glob('*.bmp'):shutil.copyfile(p,out/p.name)
