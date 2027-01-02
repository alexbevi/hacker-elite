# SPDX-License-Identifier: GPL-3.0-or-later
"""Academic Desktop workflow, timed scan, multiline input and persisted edits."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import view_pack


def packs(root, base):
    model = json.loads((base / 'manifest.json').read_text())
    editor_pack = view_pack(root, model['version'], 'editor-layout', 'academic-records')
    editor_manifest = json.loads((editor_pack / 'manifest.json').read_text())
    editor_manifest['requires'].append('person-record-editor-bindings-v1')
    modules = {key: model['view_modules'][key] for key in ('person_records', 'record_browser')}
    for module in modules.values():
        path = editor_pack / module['script']
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(base / module['script'], path)
    editor_manifest['view_modules'] = modules
    editor_manifest['views']['window']['imports'] = ['person_records']
    layout = (base / model['views']['academic-records']['script']).read_text(encoding='utf-8')
    assert layout.count('role = "other"') == 1
    (editor_pack / 'layout.lua').write_text(layout.replace('role = "other"', 'role = "notes", slot = "other"'),
                                            encoding='utf-8')
    write_json(editor_pack / 'manifest.json', editor_manifest)

    source = '''local text='hacker-elite:world.population.identity'
return {initialize=function(n)
host.world();host.company('Government','','',1,5,10,-20,false)
host.computer('ADDRESS','International Academic Database','Government',text,text,180,70,true,1,false,0,35,3,90,true,true)
host.system('ADDRESS',4,1,true)
PROXY
host.account('ADDRESS','admin','code',1);host.account('ADDRESS','readwrite','rw',2);host.account('ADDRESS','readonly','ro',4)
host.computer('9.8.7.6','Home','Government',text,text,40,60,false,1,false,16,0,1,0,true,true)
host.computer('(01234)123456','Phone','Government',text,text,40,70,false,1,false,32,0,1,0,true,true)
host.academic('ADDRESS')
local a=host.person('Ada Example',30,'9.8.7.6','9.8.7.6','(01234)123456',PHOTO,1,true)
local z=host.person('Zoë Exámple',35,'9.8.7.6','9.8.7.6','(01234)123456',2,1,true)
host.academic_record(a);host.academic_record(z);host.registered_record();return nil
end,social_security=function(n) host.world();return nil end}'''
    records = '''local function row(n, college)
host.field('Name',n);host.field('IQ','172');host.field('College',college)
host.field('University','None');host.field('Other','None');host.field('Extra','Preserve');return nil
end
return {
    generate=function(n) return row(n, 'Science      A\\nMaths      B\\n') end,
    registered=function(n) return row(n, 'Independent study') end,
}'''
    for name in ['world', 'world-proxy', 'world-custom', 'world-photo']:
        folder = root / name
        m = gameplay_pack(folder)
        m['id'] = 'org.example.academic.' + name
        m['requires'] += ['world-population-v2', 'academic-record-v1']
        m['dependencies'] = {'hacker-elite': model['version']}
        m['behaviors'], m['replacements'] = {}, {}
        for key, filename in [('world.population', 'flow'), ('records.academic', 'records')]:
            d = copy.deepcopy(model['behaviors'][key]); d['script'] = f'scripts/{filename}.lua'
            m['behaviors'][filename] = d; m['replacements']['hacker-elite:' + key] = filename
        address = '77.8.9.10' if name == 'world-custom' else '443.65.765.2'
        value = source.replace('ADDRESS', address).replace('PROXY', "host.system('" + address + "',1,5,true)" if name in ['world-proxy','world-custom'] else '')
        value = value.replace('PHOTO', '99' if name == 'world-photo' else '1')
        if name == 'world-custom': value = value.replace('International Academic Database', 'Lua Academic Store').replace('Government', 'Lua Institute')
        # Page fixtures have no mission targets or resource pools.
        m['requires'].append('mission-generation-v16')
        generation = copy.deepcopy(model['behaviors']['missions.generate'])
        generation['script'] = 'scripts/missions.lua'
        m['behaviors']['missions'] = generation
        m['replacements']['hacker-elite:missions.generate'] = 'missions'
        mission_source = behavior_script(base, 'missions.generate').read_text()
        for old in [
            'initialize=function(date, rank) return attempts(date, rank, 20, true, "") end',
            'generate=function(date, rank, connected) return attempts(date, rank, 1, false, connected) end',
        ]:
            assert mission_source.count(old) == 1
            mission_source = mission_source.replace(old, old.split('=')[0] + '=function() return nil end')
        (folder / 'scripts/missions.lua').write_text(mission_source)
        write_json(folder / 'manifest.json', m)
        (folder / 'scripts/flow.lua').write_text(value)
        (folder / 'scripts/records.lua').write_text(records)
    auth = behavior_script(base, 'world.authentication').read_text().replace('["records.read"]=3', '["records.read"]=4')
    for name in ['readonly', 'custom', 'permission-error']:
        folder = root / name; m = gameplay_pack(folder); m['id'] = 'org.example.academic.' + name
        m['dependencies'] = {'hacker-elite': model['version']}
        m['behaviors'], m['replacements'] = {}, {}
        if name in ['readonly','custom']:
            m['requires'].append('world-authentication-v10')
            d = copy.deepcopy(model['behaviors']['world.authentication']); d['script'] = 'scripts/flow.lua'
            m['behaviors']['auth'] = d; m['replacements']['hacker-elite:world.authentication'] = 'auth'
            (folder / 'scripts/flow.lua').write_text(auth)
        if name in ['custom','permission-error']:
            m['requires'].append('academic-access-v1')
            d = copy.deepcopy(model['behaviors']['records.academic-access']); d['script'] = 'scripts/access.lua'
            m['behaviors']['access'] = d; m['replacements']['hacker-elite:records.academic-access'] = 'access'
            value = 'return {permits=function(op,s,p) return "allowed" end}' if name == 'custom' else 'error("academic-ui-private-marker")'
            (folder / 'scripts/access.lua').write_text(value)
        if name == 'custom':
            m['requires'].append('views-v1')
            m['views'] = {'record-display': {'script': 'scripts/record-display.lua',
                                             'replaces': 'hacker-elite:record-presentation'}}
            (folder / 'scripts/record-display.lua').write_text('''local function empty() return "" end
local function handle(collection)
    assert(collection == "academic-records" or collection == "social-security-records")
    host.show_name(true, collection == "academic-records")
    host.show_editors(true, false)
    return "record"
end
return {open = empty, compose = empty, handle = handle}
''', encoding='utf-8')
        write_json(folder / 'manifest.json', m)
    for name, key in [('bad-record','record.subtitle'),('bad-result','updated.body')]:
        m,_ = translation_fixture(root / name,namespace='hacker-elite',locale='en',
                                 messages={'remote.academic.'+key:message('\U0010ffff')},replaces=['remote.academic.'+key])
        m['dependencies']['hacker-elite'] = model['version']; write_json(root / name / 'manifest.json',m)


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite academic UI ') as temporary:
        root=Path(temporary); fixtures(root,base); packs(root,base)
        scenario = Path(__file__).parent / 'lua/scenarios/academic_record_scan.lua'
        shutil.copyfile(scenario, root / scenario.name)
        for name,w,h in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15)]:
            (root / f'graphics/{name}.tif').write_bytes(tiff(w,h,3,bytes([30,60,90])*w*h))
        (root / 'graphics/photos').mkdir()
        for i in range(3): (root / f'graphics/photos/image{i}.tif').write_bytes(tiff(128,160,3,bytes([40+i*60,50,100])*128*160))
        font = Path(__file__).resolve().parent / 'fixtures/calendar-fallback.ttf'
        command=[str(binary),str(root),str(data),str(base),str(font)]
        result=subprocess.run(command,capture_output=True,text=True,timeout=180)
        print(result.stdout,end=''); assert result.returncode==0,result.stderr
        assert 'academic-ui-private-marker' not in result.stdout+result.stderr
        before={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns)
                for name in ['default-profiles','custom-profiles'] for p in (root/name).rglob('*') if p.is_file()}
        subprocess.run(command+['restart'],check=True,timeout=120)
        after={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns)
               for name in ['default-profiles','custom-profiles'] for p in (root/name).rglob('*') if p.is_file()}
        assert before==after,'Academic UI restoration wrote profiles'
        if '--capture' in sys.argv:
            out=Path(sys.argv[sys.argv.index('--capture')+1]);out.mkdir(parents=True,exist_ok=True)
            for p in root.glob('*.bmp'):shutil.copyfile(p,out/p.name)
