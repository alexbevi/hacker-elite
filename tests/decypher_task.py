# SPDX-License-Identifier: GPL-3.0-or-later
"""Purchased Decypher, current-grid transactions, controls and disconnected restore."""
import copy
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from criminal_entry import entry_assets
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from tiff_probe import tiff
from view_fixture import reload_fixture, view_imports, view_pack


def matrix_pack(root):
    reload_fixture(root, "matrix")
    pack = root / "matrix"
    manifest = json.loads((pack / "replacement.json").read_text())
    surface = 'host.surface("trial", 60, 140, 380, 250, "aim", "")'
    for name, layout in {
        "missing": 'host.region("trial", 60, 140, 380, 250, "aim", "")',
        "duplicate": surface + '\n' + 'host.surface("extra", 20, 30, 380, 250, "aim", "")',
        "outside": 'host.surface("trial", 900, 140, 380, 250, "aim", "")',
        "slide": surface + '\nhost.slide(0, 100, 1000)',
    }.items():
        script = f"src/ui/screens/{name}.lua"
        manifest["views"]["matrix"]["script"] = script
        write_json(pack / f"{name}.json", manifest)
        (pack / script).write_text("""
return {
  open = function() return "trial" end,
  handle = function() return "" end,
  compose = function()
    %s
    return "form"
  end,
}
""" % layout)


def rule_packs(root,base):
    model=json.loads((base/'manifest.json').read_text())
    work='local n=c+2; host.publish(n,n>=r and "complete" or "progress",n>=r and 420 or math.max(l,math.min(420,n*7)));return nil'
    target='host.random31();host.required(20,m);return nil'
    wrap=lambda t,a:'return {target=function(d,m) '+t+' end,advance=function(r,c,u,v,l) '+a+' end}'
    scripts={'custom':wrap(target,work),
             'early':wrap(target,'host.publish(c,"complete",l);return nil'),
             'fill-early':wrap(target,'local n=c+1;host.publish(n,n>=r and "complete" or "progress",420);return nil'),
             'trace-order':wrap(target,work),
             'late-error':wrap(target,'host.publish(c+1,"complete",420);error("decypher-task-private-marker")'),
             'target-error':wrap('host.random31();host.required(20,m);error("decypher-task-private-marker")',work)}
    for name,source in scripts.items():
        folder=root/name;manifest=gameplay_pack(folder);manifest['requires'].append('decypher-v1')
        manifest['dependencies']={'hacker-elite':model['version']}
        declaration=copy.deepcopy(model['behaviors']['tasks.decypher']);declaration['script']='scripts/flow.lua'
        manifest['behaviors']={'rule':declaration};manifest['replacements']={'hacker-elite:tasks.decypher':'rule'}
        (folder/'scripts/flow.lua').write_text(source)
        if name=='trace-order':
            manifest['requires'].append('world-security-v10')
            d=copy.deepcopy(model['behaviors']['world.security']);d['script']='scripts/security.lua'
            manifest['behaviors']['security']=d;manifest['replacements']['hacker-elite:world.security']='security'
            source=behavior_script(base, 'world.security').read_text();old='elseif event == "trace-request" then begin_trace()'
            assert old in source
            (folder/'scripts/security.lua').write_text(source.replace(old,'elseif event == "trace-request" then host.random31(); begin_trace()'))
        if name=='custom':
            key='decypher.ui.status.working';manifest['requires'].append('translations-v1')
            manifest['translations']=[{'namespace':'hacker-elite','locale':'en','path':'locales/overrides.json','replaces':[key]}]
            write_json(folder/'locales/overrides.json',{'format_version':1,'locale':'en','messages':{key:message('Décodage')}})
        write_json(folder/'manifest.json',manifest)
    window_flow = "tasks.decypher-window-flow"
    for name, script in {
        "wait-for-grid": """
            return {choose = function(phase, targeting, grid_active)
                if not grid_active then return "hold" end
                if targeting then return "attach" end
                if phase == "work" then return "update" end
                return "hold"
            end}
        """,
        "idle-update": 'return {choose = function() return "update" end}',
    }.items():
        folder = root / name
        pack = gameplay_pack(folder)
        pack["requires"].append("decypher-window-flow-v1")
        pack["dependencies"] = {"hacker-elite": model["version"]}
        rule = copy.deepcopy(model["behaviors"][window_flow])
        rule["script"] = "scripts/window.lua"
        pack["behaviors"] = {"window": rule}
        pack["replacements"] = {f"hacker-elite:{window_flow}": "window"}
        write_json(folder / "manifest.json", pack)
        (folder / "scripts/window.lua").write_text(script)
    folder=root/'bad-caption';key='decypher.ui.status.working'
    manifest,_=translation_fixture(folder,namespace='hacker-elite',locale='en',messages={key:message('\U0010ffff')},replaces=[key])
    manifest['dependencies']={'hacker-elite':model['version']}
    write_json(folder/'manifest.json',manifest)


def task_panel_pack(root, base):
    model = json.loads((base / "manifest.json").read_text())
    target = "decypher-window"
    panel = view_pack(root, model["version"], "decypher-panel", target, {
        "select": message("Pick a panel"), "working": message("Analyse vérifiée"),
    }, modules=view_imports(base, model, target))
    manifest = json.loads((panel / "manifest.json").read_text(encoding="utf-8"))
    extended = model["view_modules"]["extended_progress"]["script"]
    shutil.copyfile(base / extended, panel / "extended_progress.lua")
    manifest["view_modules"]["extended_progress"] = {"script": "extended_progress.lua"}
    manifest["views"]["progress"] = {
        "script": "progress.lua", "imports": ["extended_progress"], "replaces": "hacker-elite:decypher-progress",
    }
    follow = "decypher-pointer-follow"
    manifest["views"]["follow"] = {"script": "follow.lua", "replaces": "hacker-elite:" + follow}
    follow_source = (base / model["view_modules"]["pointer_follow"]["script"]).read_text(encoding="utf-8")
    (panel / "follow.lua").write_text(follow_source.replace('host.follow_when("running", "selected", 3, 0, true)',
                                                           'host.follow("running", 160, 150)'), encoding="utf-8")
    manifest["views"]["sampling"] = {
        "script": "sampling.lua", "replaces": "hacker-elite:progress-panel-sampling",
    }
    (panel / "sampling.lua").write_text('return {select = function() return "absolute" end}\n', encoding="utf-8")
    write_json(panel / "manifest.json", manifest)
    policy = (base / model["views"]["decypher-progress"]["script"]).read_text(encoding="utf-8")
    (panel / "progress.lua").write_text(policy.replace('host.move_with("float-rate", 1000)', 'host.move_in(1250)'), encoding="utf-8")
    source = (base / model["views"][target]["script"]).read_text()
    (panel / "layout.lua").write_text(
        source.replace('control("title", 265,', 'control("title", 255,')
        .replace('motion_adjustment("progress", 0, 1)', 'motion_adjustment("progress", 2, 3)')
        .replace('catalog .. "status.target"', '"decypher-panel:select"')
        .replace('catalog .. "status." .. phase, tool.style.reveal', '"decypher-panel:working", 30')
    )


def reload_panel_fixture(root, base):
    model = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    target = "decypher-window"
    pack = view_pack(root, model["version"], "decypher-panel-reload", target,
                     modules=view_imports(base, model, target))
    source = (base / model["views"][target]["script"]).read_text(encoding="utf-8")
    moved = (source.replace('control("progress", 285,', 'control("progress", 297,')
             .replace('"close.tooltip")', '"close.tooltip", "dismiss")'))
    manifest = json.loads((pack / "manifest.json").read_text(encoding="utf-8"))
    manifest["views"]["progress"] = {
        "script": "progress.lua", "replaces": "hacker-elite:decypher-progress",
    }
    (pack / "progress.lua").write_text('''return { handle = function(work, landing)
  if work then host.set_width(47) end
  if landing then host.move_in(250); return "working" end
  return ""
end }
''', encoding="utf-8")
    for name, layout in (
        ("moved", moved),
        ("bad", moved.replace('return "window"', 'error("fixture Decypher panel rejection")')),
    ):
        manifest["views"]["window"]["script"] = name + ".lua"
        write_json(pack / (name + ".json"), manifest)
        (pack / (name + ".lua")).write_text(layout, encoding="utf-8")
    shutil.copyfile(pack / "moved.json", pack / "manifest.json")
    invalid = json.loads((pack / "moved.json").read_text(encoding="utf-8"))
    invalid["views"]["sampling"] = {
        "script": "invalid-sampling.lua", "replaces": "hacker-elite:progress-panel-sampling",
    }
    (pack / "invalid-sampling.lua").write_text('return {select = function() return "unknown" end}\n', encoding="utf-8")
    write_json(pack / "invalid-sampling.json", invalid)
    keep_open = json.loads((pack / "moved.json").read_text(encoding="utf-8"))
    input_view = model["views"]["progress-panel-input"]
    keep_open["views"]["input"] = dict(
        input_view, script="keep-open.lua", replaces="hacker-elite:progress-panel-input",
    )
    controls = (base / input_view["script"]).read_text(encoding="utf-8")
    binding = '  host.on_release("close", "close")\n'
    assert controls.count(binding) == 1
    (pack / "keep-open.lua").write_text(controls.replace(binding, ""), encoding="utf-8")
    write_json(pack / "keep-open.json", keep_open)
    unsupported = copy.deepcopy(keep_open)
    unsupported["views"]["input"]["script"] = "unsupported-input.lua"
    primary = '  local command = definitions.get(program).primary'
    assert controls.count(primary) == 1
    forbidden = ('  assert(host.supports_command("select") and host.supports_command("close"))\n'
                 '  assert(not host.supports_command("start"))\n'
                 '  local command = "start"')
    (pack / "unsupported-input.lua").write_text(controls.replace(primary, forbidden), encoding="utf-8")
    write_json(pack / "unsupported-input.json", unsupported)
    for name, reaction in (("keep-landing", "none"), ("invalid-selection", "unknown")):
        selection = json.loads((pack / "moved.json").read_text(encoding="utf-8"))
        selection["views"]["selection"] = {
            "script": name + ".lua", "replaces": "hacker-elite:decypher-selection",
        }
        (pack / (name + ".lua")).write_text(
            'local function empty() return "" end\n'
            f'return {{open = empty, compose = empty, handle = function() return "{reaction}" end}}', encoding="utf-8")
        write_json(pack / (name + ".json"), selection)
    manifest["views"]["window"]["script"] = "original.lua"
    (pack / "original.lua").write_text(source, encoding="utf-8")
    del manifest["views"]["progress"]
    follow = '''local function empty() return "" end
local function compose()
  host.follow("running", %d, 4)
  host.follow("paused", 2, 9)
  return "pointer-follow"
end
return {open = empty, compose = compose, handle = empty}
'''
    for name, offset in (("follow", -8), ("invalid-follow", 1025)):
        manifest["views"]["follow"] = {
            "script": name + ".lua", "replaces": "hacker-elite:decypher-pointer-follow",
        }
        (pack / (name + ".lua")).write_text(follow % offset, encoding="utf-8")
        write_json(pack / (name + ".json"), manifest)
    manifest["views"]["follow"] = {
        "script": "unselected-follow.lua", "replaces": "hacker-elite:decypher-pointer-follow",
    }
    (pack / "unselected-follow.lua").write_text("""
local function empty() return "" end
local function compose()
  host.follow_when("running", "unselected", -11, 5, false)
  return "pointer-follow"
end
return {open = empty, compose = compose, handle = empty}
""", encoding="utf-8")
    manifest["views"]["stacking"] = {
        "script": "stacking.lua", "imports": ["overlay_policy"], "replaces": "hacker-elite:desktop-overlay-stacking",
    }
    manifest["view_modules"]["overlay_policy"] = {"script": "overlay_policy.lua"}
    overlay_policy = base / model["view_modules"]["overlay_policy"]["script"]
    shutil.copyfile(overlay_policy, pack / "overlay_policy.lua")
    (pack / "stacking.lua").write_text("""
local overlay = (...).overlay_policy
return {order = function(phase)
  if phase == "tasks" then return "" end
  return overlay.order(phase)
end}
""", encoding="utf-8")
    write_json(pack / "unselected-follow.json", manifest)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/decypher_panel_reload.lua",
                    root / "decypher_panel_reload.lua")


if __name__=='__main__':
    binary,data,base=(Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='hacker élite Decypher task ') as directory:
        root=Path(directory);fixtures(root,base);entry_assets(root);rule_packs(root,base)
        matrix_pack(root)
        task_panel_pack(root, base)
        reload_panel_fixture(root, base)
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/decypher_acceptance.lua",
                        root / "decypher_acceptance.lua")
        (root/'graphics/software/dec.tif').write_bytes(tiff(20,15,3,bytes([20,120,200])*20*15))
        command=[str(binary),str(root),str(data),str(base),str(Path(__file__).parent/'fixtures/calendar-fallback.ttf')]
        retail=[str(Path(sys.argv[sys.argv.index('--retail')+1]).resolve())] if '--retail' in sys.argv else []
        modes=['ui','acceptance','restart'] if retail else ['kernel','ui','acceptance','restart']
        if '--acceptance-only' in sys.argv: modes=['acceptance']
        for mode in modes:
            before={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()}
            result=subprocess.run(command+[mode]+retail,capture_output=True,text=True,timeout=240)
            print(result.stdout,end='');assert 'decypher-task-private-marker' not in result.stdout+result.stderr
            assert result.returncode==0,(mode,result.returncode,result.stderr)
            if mode=='restart':
                assert before=={str(p.relative_to(root)):(p.read_bytes(),p.stat().st_mtime_ns) for folder in root.glob('*-saved') for p in folder.rglob('*') if p.is_file()},'Restore wrote saved storage'
        if '--capture' in sys.argv:
            out=Path(sys.argv[sys.argv.index('--capture')+1]);out.mkdir(parents=True,exist_ok=True)
            for path in root.glob('*.bmp'):shutil.copyfile(path,out/path.name)
