# SPDX-License-Identifier: GPL-3.0-or-later
import copy
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
from catalog_fixture import write_json
from gameplay_pack_fixture import behavior_script, gameplay_pack
from obituary_screen import fixtures
from tiff_probe import tiff
from view_fixture import quicksave_feedback_pack, view_pack

if __name__ == '__main__':
    binary,data,base = (Path(x).resolve() for x in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix='he seizure ending ') as directory:
        root=Path(directory)
        fixtures(root,base)
        for pack in ("short-report", "brief-ending", "moved-slots"):
            shutil.copytree(Path(__file__).parent / "fixtures/view-packs" / pack, root / pack)
        broken = shutil.copytree(root / "moved-slots", root / "broken-slots")
        widget = broken / "src/ui/widgets/quicksaves.lua"
        widget.write_text(widget.read_text().replace('return "form"', 'error("broken widget")'))
        for script in ("ending.lua", "gateway_seizure_dispatch.lua"):
            shutil.copyfile(Path(__file__).parent / "lua/scenarios" / script, root / script)
        pressed=root/'graphics/mainmenu/exitgame_c.tif'
        pressed.parent.mkdir(parents=True,exist_ok=True)
        pressed.write_bytes(tiff(40,40,3,bytes((20,220,50))*1600))
        model=json.loads((base/'manifest.json').read_text())
        quicksave_feedback_pack(root, model['version'])
        bad_feedback = view_pack(root, model['version'], 'bad-quicksave-feedback', 'quicksave-feedback')
        (bad_feedback / 'layout.lua').write_text('''return {handle = function()
    host.notice("exit", "hacker-elite:quicksave.failed-title", "hacker-elite:quicksave.failed")
    return nil
end}
''', encoding='utf-8')
        route = view_pack(root, model['version'], 'bad-ending-route', 'live-ending-destination')
        (route / 'layout.lua').write_text("""return {handle = function(kind, reason)
  assert(kind == "fatal" and reason ~= "")
  return "missing.ending"
end}
""", encoding="utf-8")
        recovery = view_pack(root, model['version'], 'hidden-ending-recovery', 'live-ending-recovery')
        shutil.copyfile(Path(__file__).parent / "fixtures/view-packs/hidden_ending_recovery.lua",
                        recovery / "layout.lua")
        broken_ending = view_pack(root, model['version'], 'broken-ending', 'ending')
        (broken_ending / 'layout.lua').write_text("""return {
  open = function() return "waiting" end,
  handle = function() return "" end,
  compose = function() error("Broken ending layout") end
}
""", encoding="utf-8")
        for name, handlers in {
            'seizure-handler-legacy': {
                'events.gateway-seizure-warning': 'assert(host.reschedule == nil); host.apply()',
                'events.gateway-seizure': 'assert(host.reschedule == nil); host.apply()',
            },
            'seizure-handler-explicit': {
                'events.gateway-seizure': 'host.resolve_gateway_seizure(host.seizure_subject(), host.seizure_gateway_id())',
            },
            'seizure-handler-staged': {
                'events.gateway-seizure-warning': 'host.warn_gateway_seizure(host.seizure_subject(), host.seizure_gateway_id())',
                'events.gateway-seizure': """
assert(host.prepare_gateway_seizure(host.seizure_subject(), host.seizure_gateway_id()) == "none")
host.finish_gateway_seizure()
""",
            },
            'seizure-handler-selected': {
                'events.gateway-seizure-warning': 'host.select_gateway_warning("org.example.flow:selector")',
                'events.gateway-seizure': """
assert(host.select_gateway_seizure("org.example.flow:selector") == "none")
host.finish_gateway_seizure()
""",
            },
            'seizure-handler-invalid-selector': {
                'events.gateway-seizure': 'host.select_gateway_seizure("missing-selector")',
            },
            'seizure-handler-mismatch': {
                'events.gateway-seizure': 'host.resolve_gateway_seizure(host.seizure_subject(), host.seizure_gateway_id() + 1)'},
            'seizure-handler-duplicate': {
                'events.gateway-seizure': 'host.resolve_gateway_seizure(host.seizure_subject(), host.seizure_gateway_id()); host.apply()'},
            'seizure-handler-incomplete': {
                'events.gateway-seizure': 'host.prepare_gateway_seizure(host.seizure_subject(), host.seizure_gateway_id())'},
        }.items():
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            if name in ('seizure-handler-incomplete', 'seizure-handler-staged'):
                manifest['requires'].append('gateway-seizure-effects-v1')
            if name in ('seizure-handler-selected', 'seizure-handler-invalid-selector'):
                manifest['requires'].extend(['gateway-seizure-effects-v1', 'gateway-seizure-selector-v1',
                                             'world-event-handlers-v1', 'pack-gateway-seizure-selector-v1'])
            manifest['behaviors'] = {}
            manifest['replacements'] = {}
            for target, body in handlers.items():
                key = target.split('.')[-1]
                script = f'scripts/{key}.lua'
                declaration = dict(model['behaviors'][target], script=script)
                declaration.pop('one_shot', None)
                declaration.pop('event_effect', None)
                declaration.pop('imports', None)
                manifest['behaviors'][key] = declaration
                manifest['replacements'][f'hacker-elite:{target}'] = key
                (folder / script).write_text(
                    'return {accepts=function(payload) return payload=="v1" end,'
                    f'dispatch=function() {body}; return nil end}}', encoding='utf-8')
            if name == 'seizure-handler-legacy':
                manifest['behaviors']['events.copied-seizure'] = dict(
                    manifest['behaviors']['gateway-seizure'], event_effect='gateway-seizure', one_shot=True)
            write_json(folder / 'manifest.json', manifest)
        for name, source in {
            'legacy-effect-missing': 'return {run=function() host.prepare_gateway_seizure(); return nil end}',
            'legacy-effect-wrong': 'return {run=function() host.prepare_gateway_seizure(); host.apply_gateway_escape(); return nil end}',
            'legacy-effect-late': """
return {run=function()
    if host.prepare_gateway_seizure() == "none" then
        host.finish_gateway_seizure()
    else
        host.capture_gateway_disavowal("hacker-elite:seizure.disavowed.reason")
        error("private-seizure-error")
    end
    return nil
end}
""",
        }.items():
            folder = shutil.copytree(root / 'seizure-handler-legacy', root / name)
            manifest = json.loads((folder / 'manifest.json').read_text())
            target = 'world.gateway-seizure-legacy-effects'
            declaration = dict(model['behaviors'][target], script='scripts/effects.lua')
            declaration.pop('imports')
            manifest['requires'].append('legacy-seizure-effects-v1')
            manifest['behaviors']['effects'] = declaration
            manifest['replacements'][f'hacker-elite:{target}'] = 'effects'
            (folder / declaration['script']).write_text(source)
            write_json(folder / 'manifest.json', manifest)
        for name in ('seizure-selector-staged', 'seizure-selector-legacy', 'seizure-selector-error',
                     'seizure-handler-selected'):
            folder = root / name
            if name in ('seizure-selector-staged', 'seizure-selector-legacy'):
                legacy = name.removeprefix('seizure-selector-')
                shutil.copytree(root / f'seizure-handler-{legacy}', folder)
            if folder.exists():
                manifest = json.loads((folder / 'manifest.json').read_text())
            else:
                manifest = gameplay_pack(folder)
                manifest['dependencies'] = {'hacker-elite': model['version']}
            for feature in ('gateway-seizure-v2', 'gateway-seizure-selector-v1'):
                if feature not in manifest['requires']:
                    manifest['requires'].append(feature)
            selector = 'world.gateway-seizure-selector'
            manifest['behaviors']['selector'] = dict(model['behaviors'][selector], script='scripts/select.lua')
            if name != 'seizure-handler-selected':
                manifest['replacements'][f'hacker-elite:{selector}'] = 'selector'
            (folder / 'scripts/select.lua').write_text(
                'return {select=function(warning) '
                'host.bind(warning and "org.example.flow:warning-rule" or "org.example.flow:resolution-rule"); '
                'return nil end}')
            for stage in ('warning', 'resolution'):
                key = f'{stage}-rule'
                script = f'scripts/{key}.lua'
                manifest['behaviors'][key] = dict(model['behaviors']['world.gateway-seizure'], script=script)
                warning = 'return 5' if stage == 'warning' else 'error("private-seizure-error")'
                resolution = 'error("private-seizure-error")' if stage == 'warning' else 'host.outcome("none",0,0); return nil'
                if name == 'seizure-selector-error' and stage == 'resolution':
                    resolution = 'if host.is_player() then error("private-seizure-error") end; host.outcome("none",0,0); return nil'
                (folder / script).write_text(
                    f'return {{warning=function() {warning} end, resolve=function() {resolution} end}}')
            write_json(folder / 'manifest.json', manifest)
        subject_target = "world.gateway-seizure-subject"
        seizure_target = "world.gateway-seizure"
        for name in ("seizure-subject-selected", "seizure-subject-invalid"):
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            manifest["behaviors"] = {"subject": dict(model["behaviors"][subject_target], script="scripts/flow.lua")}
            manifest["replacements"] = {f"hacker-elite:{subject_target}": "subject"}
            if name == "seizure-subject-selected":
                source = 'return {classify = function(name) return name == "Unresolved warning target" end}'
                manifest["requires"].append("gateway-seizure-v2")
                manifest["behaviors"]["seizure"] = dict(model["behaviors"][seizure_target], script="scripts/seizure.lua")
                manifest["replacements"][f"hacker-elite:{seizure_target}"] = "seizure"
                (folder / "scripts/seizure.lua").write_text('''
local function warning()
    assert(host.is_player())
    return 2
end
local function resolve()
    assert(not host.is_player())
    host.outcome("none", 0, 0)
    return nil
end
return {warning = warning, resolve = resolve}
''', encoding="utf-8")
            else:
                source = '''
return {classify = function(name)
    if name == "PLAYER" then error("private-seizure-error") end
    return false
end}
'''
            (folder / "scripts/flow.lua").write_text(source, encoding="utf-8")
            write_json(folder / "manifest.json", manifest)
        for name, classifier in (
            ("seizure-subject-authored", "org.example.flow:subject"),
            ("seizure-subject-foreign", "unrelated:subject"),
        ):
            folder = shutil.copytree(root / "seizure-subject-selected", root / name)
            path = folder / "manifest.json"
            manifest = json.loads(path.read_text())
            manifest["replacements"].pop(f"hacker-elite:{subject_target}")
            manifest["requires"].extend(("gateway-seizure-effects-v1", "gateway-seizure-selector-v1",
                                         "world-event-handlers-v1", "pack-gateway-seizure-selector-v1"))
            for stage, effect in (
                ("gateway-seizure-warning", 'host.select_gateway_warning("world.gateway-seizure-selector")'),
                ("gateway-seizure", 'assert(host.select_gateway_seizure("world.gateway-seizure-selector") == "none")\n'
                                    '  host.finish_gateway_seizure()'),
            ):
                target = f"events.{stage}"
                script = f"scripts/{stage}.lua"
                declaration = dict(model["behaviors"][target], script=script)
                for key in ("one_shot", "event_effect", "imports"):
                    declaration.pop(key, None)
                manifest["behaviors"][stage] = declaration
                manifest["replacements"][f"hacker-elite:{target}"] = stage
                (folder / script).write_text(f'''
return {{accepts = function(payload) return payload == "v1" end, dispatch = function()
  host.select_gateway_seizure_subject({json.dumps(classifier)})
  {effect}
  return nil
end}}
''', encoding="utf-8")
            write_json(path, manifest)
        proximity_target = "world.gateway-warning-proximity"
        for name, handler, update in (
            ("seizure-proximity-selected", "seizure-handler-selected", "return proximity + increment + 10"),
            ("seizure-proximity-legacy", "seizure-selector-legacy", "return proximity + increment + 10"),
            ("seizure-proximity-invalid", "seizure-selector-staged", "return 0x80000000"),
        ):
            folder = shutil.copytree(root / handler, root / name)
            path = folder / "manifest.json"
            manifest = json.loads(path.read_text())
            rule = dict(model["behaviors"][proximity_target], script="scripts/proximity.lua")
            manifest["requires"].append("gateway-warning-proximity-v1")
            manifest["behaviors"]["proximity"] = rule
            if name == "seizure-proximity-selected":
                manifest["requires"].append("pack-gateway-warning-effects-v1")
                warning = folder / manifest["behaviors"]["gateway-seizure-warning"]["script"]
                warning.write_text("""
return {accepts = function(payload) return payload == "v1" end, dispatch = function()
  host.prepare_gateway_warning("org.example.flow:selector")
  host.apply_gateway_warning("org.example.flow:proximity")
  return nil
end}
""", encoding="utf-8")
            else:
                manifest["replacements"][f"hacker-elite:{proximity_target}"] = "proximity"
            write_json(path, manifest)
            (folder / rule["script"]).write_text(f"""
return {{apply = function(proximity, increment)
  assert(increment == 5)
  if proximity == 0x7fffffff then return increment end
  assert(proximity == 5)
  {update}
end}}
""", encoding="utf-8")
        incomplete = shutil.copytree(root / "seizure-proximity-selected", root / "seizure-proximity-incomplete")
        warning = incomplete / "scripts/gateway-seizure-warning.lua"
        warning.write_text(warning.read_text(encoding="utf-8").replace(
            '  host.apply_gateway_warning("org.example.flow:proximity")\n', ""), encoding="utf-8")
        for name,source in {
            'declined': 'return {warning=function(n)return -3 end,resolve=function()host.outcome("none",0,0);return nil end}',
            'forced': 'return {warning=function(n)return 2 end,resolve=function()host.outcome(host.is_player() and \"disavow\" or \"none\",0,0);return nil end}',
            'failure': 'return {warning=function(n)return 5 end,resolve=function()error("private-seizure-error") end}',
        }.items():
            folder=root/name; manifest=gameplay_pack(folder)
            manifest['dependencies']={'hacker-elite':model['version']}
            manifest['requires'].append('gateway-seizure-v2')
            declaration=copy.deepcopy(model['behaviors']['world.gateway-seizure'])
            declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'seizure':declaration}
            manifest['replacements']={'hacker-elite:world.gateway-seizure':'seizure'}
            write_json(folder/'manifest.json',manifest)
            (folder/'scripts/flow.lua').write_text(source)
        speed_target = "world.post-dispatch-speed"
        update_target = "world.dispatch-update"
        for name in ("clock-custom", "clock-invalid"):
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest["dependencies"] = {"hacker-elite": model["version"]}
            manifest["id"] = "org.example." + name
            manifest["behaviors"] = {"clock": dict(model["behaviors"][speed_target], script="scripts/clock.lua")}
            if name == "clock-custom":
                manifest["requires"].append("world-dispatch-update-v1")
                manifest["behaviors"]["update"] = dict(model["behaviors"][update_target], script="scripts/update.lua")
                manifest["replacements"] = {f"hacker-elite:{update_target}": "update"}
                (folder / "scripts/update.lua").write_text("""return {run = function()
  if host.dispatch_due("world.dispatch-policy") or host.is_terminal() then
    host.apply_speed("org.example.clock-custom:clock")
  end
  return nil
end}
""")
                outcome = "terminal and 0 or 2"
            else:
                manifest["replacements"] = {f"hacker-elite:{speed_target}": "clock"}
                outcome = "terminal and 5 or speed"
            write_json(folder / "manifest.json", manifest)
            (folder / "scripts/clock.lua").write_text(
                "return {select_speed = function(speed, terminal) return " + outcome + " end}\n")
        mail_source=behavior_script(base, 'world.mail').read_text()
        for name,command in {
            'custom':'host.ratings(77,-9,6,4,11);return "processed"',
            'error':'host.ratings(77,-9,6,4,11);error("private-seizure-error")',
            'v8':'error("private-seizure-error")',
        }.items():
            folder=root/('escape-mail-'+name);manifest=gameplay_pack(folder)
            manifest['dependencies']={'hacker-elite':model['version']}
            manifest['requires'].append('world-mail-v8' if name=='v8' else 'world-mail-v9')
            declaration=copy.deepcopy(model['behaviors']['world.mail']);declaration['script']='scripts/flow.lua'
            manifest['behaviors']={'mail':declaration};manifest['replacements']={'hacker-elite:world.mail':'mail'}
            write_json(folder/'manifest.json',manifest)
            source=mail_source.replace('    if event == "gateway-escape" then',
                '    if event == "gateway-escape" then do '+command+' end',1)
            (folder/'scripts/flow.lua').write_text(source)
        campaign_text = {
            'office': 'Field Office', 'award': 'Research clearance',
            'receipt': 'Research completion award', 'ending': 'Field research campaign closed.',
            'briefing': {'format': 'icu-mf1', 'text': 'Close the field study with {contact}.',
                         'arguments': {'contact': 'string'}},
        }
        campaign_source = """return {run=function(date, act, scene)
            if act ~= 7 or scene ~= 2 then return nil end
            host.assign_special(10, 2, 250, "Field Office", "org.example.flow:office",
                "org.example.flow:award", "org.example.flow:briefing")
            assert(host.complete_special(10, false, "org.example.flow:receipt"))
            host.record_campaign_victory("org.example.flow:award", "")
            host.end_campaign("org.example.flow:ending")
            FAIL
            return nil
        end}"""
        for name, failure in [('campaign-ending', ''), ('campaign-ending-error', 'error("private-seizure-error")')]:
            folder = root / name
            manifest = gameplay_pack(folder)
            manifest['dependencies'] = {'hacker-elite': model['version']}
            manifest['requires'] += ['messageformat-v1', 'plot-scene-v20']
            declaration = copy.deepcopy(model['behaviors']['world.plot-scene'])
            declaration['script'] = 'scripts/flow.lua'
            manifest['behaviors'] = {'scene': declaration}
            manifest['replacements'] = {'hacker-elite:world.plot-scene': 'scene'}
            write_json(folder / 'manifest.json', manifest)
            write_json(folder / 'locales/en.json', {'format_version': 1, 'locale': 'en', 'messages': campaign_text})
            (folder / declaration['script']).write_text(campaign_source.replace('FAIL', failure))
        failed_catalog = root / 'failed-rules/locales/en.json'
        catalog = json.loads(failed_catalog.read_text())
        catalog['messages'].update(campaign_text)
        write_json(failed_catalog, catalog)
        result=subprocess.run([str(binary),str(root),str(data),str(base),
            str(Path(__file__).parent.resolve()/'fixtures/calendar-fallback.ttf')],
            capture_output=True,text=True,cwd=root,timeout=300,env=os.environ.copy())
        assert all(secret not in result.stdout+result.stderr for secret in ['ending-private-key','private-seizure-error'])
        print(result.stdout,end='')
        if result.returncode: raise RuntimeError(result.stderr)
        if destination:=os.environ.get('HACKER_ELITE_TEST_CAPTURE_DIR'):
            output=Path(destination);output.mkdir(parents=True,exist_ok=True)
            for picture in root.glob('disavowed-*.bmp'): shutil.copy2(picture,output/picture.name)
