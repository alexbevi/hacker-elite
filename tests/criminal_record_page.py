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
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import view_pack


def packs(root, base):
    model = json.loads((base/'manifest.json').read_text())
    legacy = root / 'legacy-controller'
    manifest = gameplay_pack(legacy)
    manifest['dependencies'] = {'hacker-elite': model['version']}
    manifest['requires'].append('criminal-arrest-v1')
    rule = 'records.criminal-arrest'
    declaration = dict(model['behaviors'][rule], script='scripts/flow.lua')
    manifest['behaviors'] = {'arrest': declaration}
    manifest['replacements'] = {'hacker-elite:' + rule: 'arrest'}
    source = behavior_script(base, rule).read_text(encoding='utf-8')
    sequence = ('local arrest = host.arrest(180 * 60, "hacker-elite:remote.criminal.arrest.reason")\n'
                '                host.schedule(arrest)\n'
                '                host.warning(arrest, 178 * 60)')
    assert source.count(sequence) == 1
    (legacy / 'scripts/flow.lua').write_text(source.replace(sequence, 'host.schedule(180 * 60, 178 * 60)'),
                                           encoding='utf-8')
    write_json(legacy / 'manifest.json', manifest)

    for name in ['custom', 'bad-result']:
        folder = root/name
        m = gameplay_pack(folder)
        m['dependencies'] = {'hacker-elite': model['version']}
        m['requires'].append('criminal-edit-v1')
        d = copy.deepcopy(model['behaviors']['records.criminal-edit'])
        d['script'] = 'scripts/edit.lua'
        m['behaviors'] = {'edit': d}
        m['replacements'] = {'hacker-elite:records.criminal-edit': 'edit'}
        value = '"Lua é:"..c' if name == 'custom' else 'string.char(244,143,191,191)'
        (folder/'scripts/edit.lua').write_text(
            'return {can_edit=function(s)return true end,change=function(a,s,p,k,h,c) '
            'host.publish("allowed",true,'+value+');return nil end}')
        if name == 'custom':
            m['requires'] += ['translations-v1', 'criminal-arrest-v1', 'criminal-arrest-scheduling-v2']
            arrest = copy.deepcopy(model['behaviors']['records.criminal-arrest'])
            arrest['script'] = 'scripts/arrest.lua'
            m['behaviors']['arrest'] = arrest
            m['replacements']['hacker-elite:records.criminal-arrest'] = 'arrest'
            (folder/'scripts/arrest.lua').write_text('''return {
    visible = function() return true end,
    authorise = function()
        local arrest = host.arrest(900, "org.example.flow:arrest.review")
        host.warning(arrest, 780)
        host.schedule(arrest)
        return "allowed"
    end,
}
''', encoding='utf-8')
            write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en',
                'messages': {'arrest.review': message('Arrest review requested.')}})
            m["requires"].append("views-v1")
            original = model["views"]["criminal-records"]
            m["view_modules"] = {key: model["view_modules"][key] for key in original["imports"]}
            m["view_modules"]["criminal_records"] = original
            for module in m["view_modules"].values():
                module_path = folder / module["script"]
                module_path.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(base / module["script"], module_path)
            m["views"] = {"arrest-date": {"script": "scripts/arrest_date.lua",
                                         "replaces": "hacker-elite:criminal-records",
                                         "imports": ["criminal_records"]}}
            shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/criminal_arrest_date.lua",
                            folder / "scripts/arrest_date.lua")
            m['translations'] = [{'namespace': 'hacker-elite', 'locale': 'en',
                'path': 'locales/text.json', 'replaces': ['remote.criminal.record.history']}]
            write_json(folder/'locales/text.json', {'format_version': 1, 'locale': 'en',
                'messages': {'remote.criminal.record.history': message('History é')}})
        write_json(folder/'manifest.json', m)


def layout_fixture(root, base):
    version = json.loads((base/'manifest.json').read_text())['version']
    pack = view_pack(root, version, 'criminal-layout', 'criminal-records')
    manifest = json.loads((pack/'manifest.json').read_text())
    write_json(pack/'replacement.json', manifest)
    invalid = copy.deepcopy(manifest)
    invalid['views']['window']['script'] = 'invalid.lua'
    write_json(pack/'invalid.json', invalid)
    (pack/'invalid.lua').write_text("""
return {
    open = function() return "record" end,
    compose = function()
        host.region("criminal_partial", 20, 40, 60, 15, "", "")
        error("Rejected layout")
    end,
    handle = function() return "" end,
}
""")
    del manifest['views']['window']['replaces']
    write_json(pack/'original.json', manifest)
    write_json(pack/'manifest.json', manifest)
    (pack/'layout.lua').write_text("""
local value = "hacker-elite:remote.criminal.value"
return {
    open = function() return "test-record" end,
    compose = function(page)
        assert(page == "record")
        host.surface("criminal_photo", 440, 130, 128, 160, "", "")
        host.string_arg("value", "")
        host.text("criminal_name", host.format(value), "clipped-title", 600, 146, 190, 38, "", "")
        host.string_arg("value", "")
        host.text("criminal_history", host.format(value), "clipped-body", 600, 215, 210, 140, "", "")
        host.region("criminal_newconvictiontext", 600, 354, 180, 16, "edit", "")
        host.editor("conviction", "criminal_newconvictiontext", "boxed")
        host.inputs("", "criminal_history")
        return "form"
    end,
    handle = function(state, action, index)
        if action == "scan-delay" then host.command("delay", "101")
        elseif action == "photo" then host.command("image", "photos/image" .. index .. ".tif")
        elseif action == "value" then host.command("text", value)
        elseif action == "name-label" then host.command("label", "criminal_name") end
        return state
    end,
}
""")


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
        scenario = Path(__file__).parent / 'lua/scenarios/criminal_arrest_queue.lua'
        shutil.copyfile(scenario, root / scenario.name)
        layout_fixture(root, base)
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
