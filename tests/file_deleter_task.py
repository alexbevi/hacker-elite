# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from catalog_fixture import write_json, message
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import view_imports, view_pack


if __name__ == '__main__':
    binary, data, base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite deletion task ') as directory:
        root = Path(directory)
        fixtures(root, base)
        for name,width,height in [('userid',220,120),('proceed',80,15),('proceed_h',80,15),('proceed_c',80,15)]:
            (root/f'graphics/{name}.tif').write_bytes(tiff(width,height,3,bytes([30,60,90])*width*height))
        (root/'graphics/software/del.tif').write_bytes(tiff(20,15,3,bytes([80,160,30])*20*15))
        model = json.loads((base/'manifest.json').read_text())
        folder = view_pack(root, model['version'], 'deleter-window', 'file-deleter-window',
                           {'ready': 'Pick a file', 'done': 'File removed'})
        (folder / 'layout.lua').write_text('''local function empty() return "" end
local function compose()
    host.control("title", 205, 430, 20, 15, "select")
    host.control("border", 236, 430, 82, 15, "")
    host.control("progress", 236, 431, 82, 13, "")
    host.control("close", 335, 431, 13, 13, "close")
    host.move_offset("progress", 33, 4)
    host.move_offset("close", 132, 5)
    host.sprite("icon", "software/del.tif")
    host.sprite("close", "close.tif")
    host.sprite("close-hover", "close_h.tif")
    host.sprite("close-pressed", "close_c.tif")
    host.work_captions()
    host.work_progress_policy()
    host.caption("status.target", "hacker-elite:file-deleter.ui.status.target", 50)
    host.caption("status.ready", "deleter-window:ready", 0)
    host.caption("status.removed", "deleter-window:done", 0)
    host.caption("status.deleting", "hacker-elite:file-deleter.ui.status.deleting", 0)
    return "window"
end
local function handle(version, previous, phase)
    if phase == "target" and phase ~= previous then
        host.reset_progress()
        return "status.ready"
    end
    if phase == "finished" and phase ~= previous then return "status.removed" end
    if phase == "deleting" then
        if phase ~= previous then return "status.deleting" end
        host.update_progress()
    end
    return ""
end
return {open = empty, compose = compose, handle = handle}
''')
        shutil.copyfile(Path(__file__).parent / 'lua/scenarios/file_deleter.lua', root / 'file_deleter.lua')
        defrag_labels = {'ready': 'Begin pass', 'stop': 'Stop pass', 'finished': 'Packed'}
        defrag_view = '''local function empty() return "" end
local function compose()
    host.control("title", 225, 450, 80, 16, "")
    host.control("border", 320, 450, 90, 15, "start")
    host.control("progress", 320, 452, 90, 13, "")
    host.control("close", 425, 450, 75, 16, "close")
    host.label("title", "defrag-window:ready")
    host.label("close", "defrag-window:stop")
    host.work_captions()
    host.work_progress_policy()
    host.caption("status.target", "hacker-elite:defrag.ui.status.target", 0)
    host.caption("status.working", "hacker-elite:defrag.ui.status.working", 0)
    host.caption("status.packed", "defrag-window:finished", 0)
    return "window"
end
local function handle(version, previous, phase)
    if phase == "finished" then return "status.packed" end
    host.update_progress()
    if previous == "target" then return "status.working" end
    return ""
end
return {open = empty, compose = compose, handle = handle}
'''
        folder = view_pack(root, model['version'], 'defrag-window', 'defrag-window', defrag_labels)
        (folder / 'layout.lua').write_text(defrag_view)
        shutil.copyfile(folder / "manifest.json", folder / "original.json")
        styled = defrag_view.replace('    host.label("close", "defrag-window:stop")', '''    host.label("close", "defrag-window:stop")
    host.label_fill("title", "normal", 0x204080)
    host.label_fill("close", "normal", 0x804020)
    host.label_fill("close", "hover", 0x208040)
    host.label_fill("close", "pressed", 0x402080)
    host.label_offset("close", 22, 12)
    host.caption_offset(13, 11)''')
        (folder / "styled.lua").write_text(styled, encoding="utf-8")
        (folder / "bad-style.lua").write_text(
            styled.replace('host.label_offset("close", 22, 12)', 'host.label_offset("close", 75, 12)'),
            encoding="utf-8",
        )
        (folder / "bad-caption-placement.lua").write_text(
            styled.replace('host.caption_offset(13, 11)', 'host.caption_offset(90, 11)'),
            encoding="utf-8",
        )
        manifest = json.loads((folder / "manifest.json").read_text())
        for name in ("styled", "bad-style", "bad-caption-placement"):
            manifest["views"]["window"]["script"] = name + ".lua"
            write_json(folder / (name + ".json"), manifest)
        folder = view_pack(root, model['version'], 'defrag-bad-view', 'defrag-window', defrag_labels)
        (folder / 'layout.lua').write_text(
            defrag_view.replace('defrag-window:', 'defrag-bad-view:')
                       .replace('then return "status.packed"', 'then return "status.undeclared"')
        )
        shutil.copyfile(Path(__file__).parent / 'lua/scenarios/defrag.lua', root / 'defrag.lua')
        folder = view_pack(root, model['version'], 'defrag-start-policy', 'defrag-start')
        (folder / 'layout.lua').write_text('''return {start = function(running, started)
    assert(running and not started)
    return false
end}
''')
        (folder / 'allow.lua').write_text('''return {start = function(running, started)
    return running and not started
end}
''')
        manifest = json.loads((folder / 'manifest.json').read_text())
        (folder / 'release.lua').write_text('''return {replace = function(capability, pending, incoming)
    assert(capability == "defrag" and pending == "close" and incoming == "start")
    return true
end}
''')
        manifest['views']['release'] = {'script': 'release.lua', 'replaces': 'hacker-elite:file-tool-release'}
        write_json(folder / 'manifest.json', manifest)
        manifest['views']['window']['script'] = 'allow.lua'
        for name, action in (
            ('bad-action', 'assert(host.start_allowed()); return "close"'),
            ('legacy-action', """
    if pending == "start" then return host.start_allowed() and pending or "" end
    return host.window_allowed() and pending or ""
"""),
            ('command-with-argument', 'assert(host.start_allowed()); host.command(pending, "unexpected"); return capability'),
            ('command-without-permission', 'host.command(pending, ""); return capability'),
            ('duplicate-command', """
    assert(host.start_allowed())
    host.command(pending, "")
    host.command(pending, "")
    return capability
"""),
        ):
            (folder / (name + '.lua')).write_text(f'''local function empty() return "" end
local function handle(capability, pending, running, started)
    assert(capability == "defrag")
    {action}
end
return {{open = empty, handle = handle, compose = empty}}
''', encoding='utf-8')
            manifest['views']['action'] = {'script': name + '.lua', 'replaces': 'hacker-elite:file-tool-action'}
            write_json(folder / (name + '.json'), manifest)
        router = 'task-window-routing'
        routes = (base / model['views'][router]['script']).read_text()
        prefix = 'local function handle(capability, phase, visible, following, running, device_kind)\n'
        guard = '  if capability == "defrag" and phase == "close" then return capability end\n'
        folder = view_pack(root, model['version'], 'defrag-close-policy', router,
                           modules=view_imports(base, model, router))
        (folder / 'layout.lua').write_text(routes.replace(prefix, prefix + guard))
        default = behavior_script(base, 'tasks.file-deleter').read_text()
        for name in ['custom','provider-error']:
            folder = root/name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite':model['version']}
            manifest['requires'].append('file-deleter-v1')
            declaration = copy.deepcopy(model['behaviors']['tasks.file-deleter'])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'deleter':declaration}
            manifest['replacements'] = {'hacker-elite:tasks.file-deleter':'deleter'}
            source = default.replace('size * 9','size * 2 + 1').replace('completed + units','completed + units * 3')
            if name == 'provider-error': source = default.replace('host.publish(next, next >= required)','host.publish(next,true);error("deletion-private-marker")')
            write_json(folder/'manifest.json',manifest)
            (folder/'scripts/flow.lua').write_text(source)
        target = 'tasks.file-deleter-state'
        source = behavior_script(base, target).read_text()
        pickup = 'if host.pickup_eligible() then host.pickup() end'
        legacy = source.replace(pickup, 'host.pickup()')
        for name, rule, modern in [
            ('hold-finished', legacy.replace('return "reset"', 'return "hold"'), False),
            ('unguarded-erase', legacy.replace('if host.advance() then', 'if available then'), False),
            ('decline-pickup', source.replace(pickup, 'return'), True),
            ('ineligible-pickup', legacy, True),
        ]:
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('file-deleter-v1')
            if modern:
                manifest['requires'].append('file-deleter-pickup-v2')
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'state': declaration}
            manifest['replacements'] = {f'hacker-elite:{target}': 'state'}
            write_json(folder / 'manifest.json', manifest)
            (folder / 'scripts/flow.lua').write_text(rule)
        target = 'tasks.file-deleter-target'
        source = behavior_script(base, target).read_text()
        for name, script in [
            ('reject-remote', source.replace('size, _)', 'size, remote)').replace('size >= 0', 'size >= 0 and not remote')),
            ('bind-empty', 'return {accept = function() return true end}'),
        ]:
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'].append('file-deleter-v1')
            declaration = copy.deepcopy(model['behaviors'][target])
            declaration['script'] = 'scripts/target.lua'
            manifest['behaviors'] = {'target': declaration}
            manifest['replacements'] = {f'hacker-elite:{target}': 'target'}
            (folder / 'scripts/target.lua').write_text(script)
            if name == 'reject-remote':
                work = copy.deepcopy(model['behaviors']['tasks.file-deleter'])
                work['script'] = 'scripts/work.lua'
                manifest['behaviors']['work'] = work
                manifest['replacements']['hacker-elite:tasks.file-deleter'] = 'work'
                (folder / 'scripts/work.lua').write_text(default.replace(
                    'return size * 9', 'assert(size ~= 6); return size * 9'))
            write_json(folder / 'manifest.json', manifest)
        folder = root / 'defrag-custom'
        pack = gameplay_pack(folder)
        pack['dependencies'] = {'hacker-elite': model['version']}
        pack['requires'].append('file-defrag-v1')
        rule = copy.deepcopy(model['behaviors']['files.defrag'])
        rule['script'] = 'scripts/flow.lua'
        pack['behaviors'] = {'defrag': rule}
        pack['replacements'] = {'hacker-elite:files.defrag': 'defrag'}
        write_json(folder/'manifest.json', pack)
        (folder/'scripts/flow.lua').write_text('return {required=function() return 1 end, scan=function() return 1 end}')
        completion = 'files.defrag-completion'
        for name, condition in [('defrag-early', 'completed >= 3 or completed == required'),
                                ('defrag-overdue', 'false')]:
            folder = root / name
            pack = gameplay_pack(folder)
            pack['dependencies'] = {'hacker-elite': model['version']}
            pack['requires'].append('file-defrag-v1')
            rule = copy.deepcopy(model['behaviors'][completion])
            rule['script'] = 'scripts/completion.lua'
            pack['behaviors'] = {'completion': rule}
            pack['replacements'] = {f'hacker-elite:{completion}': 'completion'}
            (folder / 'scripts/completion.lua').write_text(
                f'return {{finished = function(completed, required) return {condition} end}}')
            write_json(folder / 'manifest.json', pack)
        settlement = 'files.defrag-settlement'
        for name, reason, result in (
            ('defrag-discard-full', 'finish', 'discard'),
            ('defrag-discard-close', 'close', 'discard'),
            ('defrag-bad-settlement', 'finish', 'invalid'),
        ):
            folder = root / name
            pack = gameplay_pack(folder)
            pack['dependencies'] = {'hacker-elite': model['version']}
            pack['requires'].append('file-defrag-v1')
            pack['behaviors'] = {'settlement': dict(model['behaviors'][settlement], script='scripts/flow.lua')}
            pack['replacements'] = {f'hacker-elite:{settlement}': 'settlement'}
            write_json(folder / 'manifest.json', pack)
            check = 'completed == required' if reason == 'finish' else 'completed > 0 and completed < required'
            (folder / 'scripts/flow.lua').write_text(f'''
return {{settle = function(reason, completed, required)
    assert(reason == "{reason}" and {check})
    return "{result}"
end}}
''', encoding='utf-8')
        placement = 'files.defrag-placement'
        for name, source in [
            ('defrag-defer-full', 'return {place = function(size) assert(size == 2); return false end}'),
            ('defrag-oversize', 'return {place = function() return true end}'),
        ]:
            folder = root / name
            pack = gameplay_pack(folder)
            pack['dependencies'] = {'hacker-elite': model['version']}
            pack['requires'].append('file-defrag-v1')
            rule = copy.deepcopy(model['behaviors'][placement])
            rule['script'] = 'scripts/placement.lua'
            pack['behaviors'] = {'placement': rule}
            pack['replacements'] = {f'hacker-elite:{placement}': 'placement'}
            (folder / 'scripts/placement.lua').write_text(source)
            write_json(folder / 'manifest.json', pack)
        final_placement = 'files.defrag-final-placement'
        for name, source in [
            ('defrag-last-fit-close', '''return {choose = function(size, count)
                for i = count, 1, -1 do
                    if host.free_size(i) >= size then return i end
                end
                return 0
            end}'''),
            ('defrag-bad-final', '''local placed = false
            return {choose = function(_, count)
                if placed then return count + 1 end
                placed = true
                return 1
            end}'''),
        ]:
            folder = root / name
            pack = gameplay_pack(folder)
            pack['dependencies'] = {'hacker-elite': model['version']}
            pack['requires'].append('file-defrag-v1')
            pack['behaviors'] = {}
            pack['replacements'] = {}
            for target, script, name in [
                (placement, 'return {place = function() return false end}', 'defer'),
                (final_placement, source, 'choose'),
            ]:
                rule = copy.deepcopy(model['behaviors'][target])
                rule['script'] = f'scripts/{name}.lua'
                pack['behaviors'][name] = rule
                pack['replacements'][f'hacker-elite:{target}'] = name
                (folder / rule['script']).write_text(script)
            write_json(folder / 'manifest.json', pack)
        manifest,_ = translation_fixture(root/'bad-caption',namespace='hacker-elite',locale='en',
            messages={'file-deleter.ui.status.finished':message('\U0010ffff')},replaces=['file-deleter.ui.status.finished'])
        manifest['dependencies'] = {'hacker-elite':model['version']}
        write_json(root/'bad-caption/manifest.json',manifest)
        resources = os.environ.get('HE_DELETION_UI_RETAIL_ROOT',str(root))
        layout = os.environ.get('HE_DELETION_UI_RETAIL_LAYOUT','macos')
        for resume in [[],['default'],['custom']]:
            result = subprocess.run([str(binary),str(root),str(data),str(base),
                str(Path(__file__).parent/'fixtures/calendar-fallback.ttf'),resources,layout,*resume],
                cwd=root,capture_output=True,text=True,timeout=180)
            assert 'deletion-private-marker' not in result.stdout+result.stderr
            print(result.stdout,end='')
            assert result.returncode == 0,result.stderr
