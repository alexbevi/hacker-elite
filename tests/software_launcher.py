# SPDX-License-Identifier: GPL-3.0-or-later

"""Check pack-owned software menus, deadlines and publication with authored data."""

import copy
import json
import shutil
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import message, replace_text, write_json
from catalog_selection_fixture import translation_fixture
from desktop_connection import fixtures as connection_fixtures
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images
from tiff_probe import tiff
from view_fixture import view_imports, view_pack


def fixtures(root, base):
    tests = Path(__file__).parent.resolve()
    shutil.copyfile(tests / "lua/scenarios/software_launcher.lua", root / "launcher.lua")
    shutil.copyfile(tests / "lua/scenarios/revelation_tracker.lua", root / "revelation_tracker.lua")
    shutil.copyfile(tests / "lua/scenarios/ip_lookup_window.lua", root / "ip_lookup_window.lua")
    shutil.copyfile(tests / "lua/scenarios/task_window_routing.lua", root / "task_window_routing.lua")
    shutil.copyfile(tests / "lua/scenarios/file_tool_launch.lua", root / "file_tool_launch.lua")
    shutil.copyfile(tests / "lua/scenarios/progress_tool_reload.lua", root / "progress_tool_reload.lua")
    shutil.copyfile(tests / "lua/scenarios/tutorial_reload.lua", root / "tutorial_reload.lua")
    manifest = json.loads((base / "manifest.json").read_text(encoding="utf-8"))
    launch_target = "software.launch"
    folder = root / "software-task-launch"
    pack = gameplay_pack(folder)
    pack["id"] = "software-task-launch"
    pack["requires"].append("software-launch-v1")
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    rule = copy.deepcopy(manifest["behaviors"][launch_target])
    rule["script"] = "scripts/launch.lua"
    pack["behaviors"] = {"launch": rule}
    pack["replacements"] = {"hacker-elite:" + launch_target: "launch"}
    log_target = "software.log-tools"
    log_rule = copy.deepcopy(manifest["behaviors"][log_target])
    log_rule["script"] = "scripts/log_tools.lua"
    pack["behaviors"]["log_tools"] = log_rule
    pack["replacements"]["hacker-elite:" + log_target] = "log_tools"
    shutil.copyfile(tests / "fixtures/rule-packs/log_tool_launch.lua", folder / log_rule["script"])
    tutorial_target = "software.tutorial"
    tutorial_rule = copy.deepcopy(manifest["behaviors"][tutorial_target])
    tutorial_rule["script"] = "scripts/tutorial.lua"
    pack["behaviors"]["tutorial"] = tutorial_rule
    pack["replacements"]["hacker-elite:" + tutorial_target] = "tutorial"
    shutil.copyfile(tests / "fixtures/rule-packs/tutorial_launch.lua", folder / tutorial_rule["script"])
    challenge_target = "software.challenge-tools"
    challenge_rule = copy.deepcopy(manifest["behaviors"][challenge_target])
    challenge_rule["script"] = "scripts/challenge_tools.lua"
    pack["behaviors"]["challenge_tools"] = challenge_rule
    pack["replacements"]["hacker-elite:" + challenge_target] = "challenge_tools"
    shutil.copyfile(tests / "fixtures/rule-packs/challenge_tool_launch.lua", folder / challenge_rule["script"])
    bypass_target = "software.bypass-tools"
    bypass_rule = copy.deepcopy(manifest["behaviors"][bypass_target])
    bypass_rule["script"] = "scripts/bypass_tools.lua"
    pack["behaviors"]["bypass_tools"] = bypass_rule
    pack["replacements"]["hacker-elite:" + bypass_target] = "bypass_tools"
    (folder / bypass_rule["script"]).write_text("""
return {select = function(title)
  if title == "Pack_Monitor_Tool" then return "monitor-bypass" end
  return "legacy"
end}
""", encoding="utf-8")
    password_target = "software.password-tools"
    password_rule = copy.deepcopy(manifest["behaviors"][password_target])
    password_rule["script"] = "scripts/password_tools.lua"
    pack["behaviors"]["password_tools"] = password_rule
    pack["replacements"]["hacker-elite:" + password_target] = "password_tools"
    (folder / password_rule["script"]).write_text("""
return {select = function(title, version)
  if title == "Pack_Password_Tool" then return "password-breaker" end
  if title == "Pack_Dictionary_Tool" and version == 1 then return "dictionary-hacker" end
  return "legacy"
end}
""", encoding="utf-8")
    disabler_target = "software.security-disablers"
    disabler_rule = copy.deepcopy(manifest["behaviors"][disabler_target])
    disabler_rule["script"] = "scripts/disablers.lua"
    pack["behaviors"]["disablers"] = disabler_rule
    pack["replacements"]["hacker-elite:" + disabler_target] = "disablers"
    (folder / disabler_rule["script"]).write_text("""
local programs = {Pack_Firewall_Disabler = "firewall-disable", Pack_Proxy_Disabler = "proxy-disable"}
return {select = function(title) return programs[title] or "legacy" end}
""", encoding="utf-8")
    lan_target = "software.lan-tools"
    lan_rule = copy.deepcopy(manifest["behaviors"][lan_target])
    lan_rule["script"] = "scripts/lan_tools.lua"
    pack["behaviors"]["lan_tools"] = lan_rule
    pack["replacements"]["hacker-elite:" + lan_target] = "lan_tools"
    (folder / lan_rule["script"]).write_text("""
return {select = function(title)
  if title == "Pack_Lan_Scan" then return "lan-scan" end
  return "legacy"
end}
""", encoding="utf-8")
    (folder / "scripts/launch.lua").write_text("""
local file_tools = {"file-copier", "file-deleter", "defrag"}
return {select = function(title, version)
  if title == "Pack_Campaign_Tracker" then return "revelation-tracker" end
  if title == "Pack_Trace" then return "trace-tracker" end
  if title == "Pack_File_Utility" then return file_tools[version] or "unavailable" end
  if title ~= "Pack_Address_Tool" then return "legacy" end
  if version == 2 then return "ip-probe" end
  if version == 3 then return "unknown-fixture-capability" end
  return "unavailable"
end}
""", encoding="utf-8")

    trace_view = "trace-tracker-window"
    trace = (base / manifest["views"][trace_view]["script"]).read_text(encoding="utf-8")
    custom_trace = (trace.replace("909, 753, 500", "869, 740, 550")
                    .replace('13, 13, 85, "close"', '13, 13, 85, "dismiss"')
                    .replace('local actions = {close = "close"', 'local actions = {dismiss = "close"'))
    pack["requires"].append("views-v1")
    pack["views"] = {"trace": {"script": "layout.lua", "replaces": "hacker-elite:" + trace_view}}
    write_json(folder / "manifest.json", pack)
    (folder / "layout.lua").write_text(custom_trace, encoding="utf-8")

    for variant, owns_admission in (("legacy-lan-launch", False), ("alternate-lan-launch", True)):
        folder = root / ("software-" + variant)
        pack = gameplay_pack(folder)
        pack["requires"].append("software-launch-v1")
        pack["dependencies"] = {"hacker-elite": manifest["version"]}
        rule = copy.deepcopy(manifest["behaviors"]["software.launch-routing"])
        rule["script"] = "scripts/launch.lua"
        pack["behaviors"] = {"launch": rule}
        pack["replacements"] = {"hacker-elite:software.launch-routing": "launch"}
        admission = ""
        if owns_admission:
            pack["requires"].append("software-lan-launch-v1")
            admission = 'if not host.has_gateway_upgrade("HUD_ConnectionAnalysis") then return "unavailable" end'
        (folder / rule["script"]).write_text(f'''
return {{select = function(title, version, category)
  if title ~= "LAN_Scan" or version ~= 2.5 or category ~= 6 then return "legacy" end
  {admission}
  return "lan-scan"
end}}
''', encoding="utf-8")
        write_json(folder / "manifest.json", pack)

    folder = root / "software-launch-order"
    pack = gameplay_pack(folder)
    pack["id"] = "software-launch-order"
    pack["requires"].append("software-launch-v1")
    pack["dependencies"] = {"hacker-elite": manifest["version"]}
    pack["behaviors"] = {}
    pack["replacements"] = {}
    for name, target, source in (
        ("route", "software.launch-routing", """
return {select = function(title)
  if title == "Router_Loop" then
    return host.select_provider("hacker-elite:software.launch-routing")
  end
  return host.select_provider("hacker-elite:software.launch")
end}
"""),
        ("general", "software.launch", """
return {select = function(title, version)
  if title == "Pack_Tutorial" and version == 2.5 then return "tutorial" end
  return "legacy"
end}
"""),
        ("tutorial", "software.tutorial", "return {select = function() return 'unavailable' end}"),
    ):
        rule = copy.deepcopy(manifest["behaviors"][target])
        rule["script"] = f"scripts/{name}.lua"
        pack["behaviors"][name] = rule
        pack["replacements"]["hacker-elite:" + target] = name
        (folder / rule["script"]).write_text(source, encoding="utf-8")
    write_json(folder / "manifest.json", pack)

    folder = root / "software-lookup-background"
    selection = gameplay_pack(folder)
    selection["requires"].append("task-cpu-policy-v1")
    selection["dependencies"] = {"hacker-elite": manifest["version"]}
    rule = copy.deepcopy(manifest["behaviors"]["tasks.selection"])
    rule["script"] = "scripts/flow.lua"
    selection["behaviors"] = {"selection": rule}
    selection["replacements"] = {"hacker-elite:tasks.selection": "selection"}
    write_json(folder / "manifest.json", selection)
    (folder / rule["script"]).write_text("""
return {choose = function(event, title)
  if event == "launch" then return title ~= "IP_Lookup" end
  return event == "complete-target"
end}
""", encoding="utf-8")

    lookup_view = "ip-lookup-window"
    lookup = (base / manifest["views"][lookup_view]["script"]).read_text(encoding="utf-8")
    moved = (lookup.replace("325, 444, 185, 14", "351, 444, 185, 14")
             .replace("510, 445, 13, 13", "540, 445, 13, 13")
             .replace('host.input(id, key .. "enter", key .. "not-found", 50)',
                      'host.input(id, "software-lookup-view:prompt", "software-lookup-view:missing", 50)'))
    for name, layout, messages in (
        ("software-lookup-view", moved,
         {"prompt": message("Game address"), "missing": message("Not in this game")}),
        ("software-lookup-invalid", lookup.replace("host.input(id, ", 'host.input(id .. " missing", '), None),
    ):
        folder = view_pack(root, manifest["version"], name, lookup_view, messages)
        (folder / "layout.lua").write_text(layout, encoding="utf-8")

    legacy_adapter = root / "software-lookup-view"
    adapter_manifest = json.loads((legacy_adapter / "manifest.json").read_text(encoding="utf-8"))
    adapter_manifest["views"]["legacy-adapter"] = {
        "script": "adapter.lua", "replaces": "hacker-elite:task-window-presenter-binding",
    }
    write_json(legacy_adapter / "manifest.json", adapter_manifest)
    (legacy_adapter / "adapter.lua").write_text("""
return {resolve = function(kind, requested)
  assert(kind == "ip-lookup" and requested == "canvas-task")
  host.command("ip-lookup", kind)
  return nil
end}
""", encoding="utf-8")

    lookup_reload = view_pack(root, manifest["version"], "software-lookup-reload", lookup_view, {
        "lookup-missing": message("Lookup found no address"),
        "probe-missing": message("Probe found no computer"),
    })
    lookup_manifest = json.loads((lookup_reload / "manifest.json").read_text(encoding="utf-8"))
    lookup_manifest["views"]["feedback"] = {
        "script": "feedback.lua", "replaces": "hacker-elite:ip-lookup-feedback",
    }
    feedback = """
return {caption = function(outcome, probe)
  if outcome == "missing" then
    return "software-lookup-reload:" .. (probe and "probe-missing" or "lookup-missing")
  end
  return ({reset = "prompt", located = "name", reported = ""})[outcome]
end}
"""
    (lookup_reload / "feedback.lua").write_text(feedback, encoding="utf-8")
    updated = (lookup.replace('id("display")', 'id("address")')
               .replace('id("go")', 'id("find")')
               .replace('"go", key .. "go.tooltip"', '"search", key .. "go.tooltip"')
               .replace('action == "go"', 'action == "search"')
               .replace("325, 444, 185", "335, 444, 185")
               .replace("326, 475, 185", "336, 475, 185")
               .replace("510, 445, 13", "535, 445, 13")
               .replace("513, 475, 65", "535, 475, 65"))
    for name, source in (
        ("moved", updated),
        ("bad", updated.replace("host.input(id, ", 'host.input(id .. " missing", ')),
    ):
        lookup_manifest["views"]["window"]["script"] = name + ".lua"
        write_json(lookup_reload / (name + ".json"), lookup_manifest)
        (lookup_reload / (name + ".lua")).write_text(source, encoding="utf-8")
    shutil.copyfile(lookup_reload / "moved.json", lookup_reload / "manifest.json")
    invalid_feedback = json.loads((lookup_reload / "moved.json").read_text(encoding="utf-8"))
    invalid_feedback["views"]["feedback"]["script"] = "bad-feedback.lua"
    write_json(lookup_reload / "bad-feedback.json", invalid_feedback)
    (lookup_reload / "bad-feedback.lua").write_text(
        'return {caption = function(outcome) return outcome == "missing" and "name" or "" end}', encoding="utf-8")

    target = "revelation-tracker-window"
    source = (base / manifest["views"][target]["script"]).read_text(encoding="utf-8")
    custom = (source.replace("now + 4000", "now + 5000")
              .replace('"button", 64, 124, 246', '"button", 76, 124, 234')
              .replace('id("list"), 64, 156, 318', 'id("list"), 76, 156, 306')
              .replace('host.format(key .. heading, 0)',
                       'host.format(heading == "clear" and "software-tracker-view:clear" or key .. heading, 0)'))
    rejected = source.replace('  return "window"', '  error("fixture Tracker layout rejection")')
    for name, script, messages in (
        ("software-tracker-view", custom, {"clear": message("Network clear")}),
        ("software-tracker-error", rejected, None),
    ):
        folder = view_pack(root, manifest["version"], name, target, messages)
        (folder / "layout.lua").write_text(script, encoding="utf-8")

    router = "task-window-routing"
    router_modules = view_imports(base, manifest, router)
    reload_pack = view_pack(root, manifest["version"], "software-tracker-reload", target,
                            {"clear": message("Network clear")}, modules=router_modules)
    reload_manifest = json.loads((reload_pack / "manifest.json").read_text(encoding="utf-8"))
    reload_source = custom.replace("software-tracker-view:", "software-tracker-reload:")
    router_imports = reload_manifest["views"]["window"].pop("imports")
    router_source = (base / manifest["views"][router]["script"]).read_text(encoding="utf-8")
    prefix = 'local function handle(capability, phase, visible, following, running, device_kind)\n'
    ignore_controls = """  if capability == "revelation-tracker" and (phase == "focus" or phase == "close") then
    return capability
  end
"""
    (reload_pack / "listening-router.lua").write_text(
        router_source.replace(prefix, prefix + ignore_controls), encoding="utf-8")
    for phase, script in (
        ("listening", reload_source),
        ("report", reload_source.replace('"button", 76, 124, 234', '"button", 84, 124, 226')),
        ("rejected", reload_source.replace('host.report(table.concat(lines, "\\n"), #lines == 1)',
                                           'host.report("Candidate report", true)\n  host.report("Duplicate report", false)')),
    ):
        reload_manifest["views"]["window"]["script"] = phase + ".lua"
        if phase == "listening":
            reload_manifest["views"]["router"] = {
                "script": "listening-router.lua", "replaces": "hacker-elite:" + router, "imports": router_imports,
            }
        else:
            reload_manifest["views"].pop("router", None)
        write_json(reload_pack / (phase + ".json"), reload_manifest)
        (reload_pack / (phase + ".lua")).write_text(script, encoding="utf-8")
    shutil.copyfile(reload_pack / "listening.json", reload_pack / "manifest.json")

    target = "tutorial-window"
    tutorial_pack = view_pack(root, manifest["version"], "software-tutorial-reload", target,
                              {"title": message("Reloaded Tutorial")})
    tutorial = (base / manifest["views"][target]["script"]).read_text(encoding="utf-8")
    moved = (tutorial.replace('local x, y = 200, 400', 'local x, y = 220, 400')
             .replace('control("next", "next",', 'control("next", "advance",')
             .replace('ui .. label, action', '(label == "title" and "software-tutorial-reload:title" or ui .. label), action'))
    tutorial_manifest = json.loads((tutorial_pack / "manifest.json").read_text(encoding="utf-8"))
    tutorial_manifest["views"]["anchors"] = {
        "script": "anchors.lua", "replaces": "hacker-elite:tutorial-body-anchors",
    }
    (tutorial_pack / "anchors.lua").write_text(
        'return {select = function() host.follow_body_bottom("skip"); return nil end}', encoding="utf-8")
    (tutorial_pack / "invalid_anchor.lua").write_text(
        'return {select = function() host.follow_body_bottom("title"); return nil end}', encoding="utf-8")
    for name, script in (
        ("moved", moved),
        ("bad", moved.replace('return "lesson"', 'error("fixture Tutorial reveal rejection")')),
        ("bad-anchor", moved),
    ):
        tutorial_manifest["views"]["window"]["script"] = name + ".lua"
        tutorial_manifest["views"]["anchors"]["script"] = "invalid_anchor.lua" if name == "bad-anchor" else "anchors.lua"
        write_json(tutorial_pack / (name + ".json"), tutorial_manifest)
        (tutorial_pack / (name + ".lua")).write_text(script, encoding="utf-8")
    shutil.copyfile(tutorial_pack / "moved.json", tutorial_pack / "manifest.json")
    translations = {
        "tutorial.desktop.welcome.prompt": message("Welcome\nTo the Tutorial\nUse these controls\nRead each lesson\nClick Next"),
        "tutorial.desktop.move.prompt": message("Move the tutorial."),
    }
    translation_dir = root / "software-tutorial-wrapping"
    translation, _ = translation_fixture(translation_dir, namespace="hacker-elite", locale="en",
                                         messages=translations, replaces=list(translations))
    translation["dependencies"]["hacker-elite"] = manifest["version"]
    write_json(translation_dir / "manifest.json", translation)

    target = "progress-tool-window"
    progress_pack = view_pack(root, manifest["version"], "software-progress-reload", target,
                              {"progress": message("Reloaded work"), "updated": message("Named progress")},
                              modules=view_imports(base, manifest, target))
    progress_source = (base / manifest["views"][target]["script"]).read_text(encoding="utf-8")
    named_caption = 'host.caption("updated", "software-progress-reload:updated", 0)'
    moved = (progress_source.replace('control("title", 265,', 'control("title", 254,')
             .replace('"close.tooltip")', '"close.tooltip", "dismiss")')
             .replace('key .. "title", 0', '"software-progress-reload:progress", 0')
             .replace('for _, phase in ipairs(tool.style.captions) do\n'
                      '    host.caption(phase, key .. "status." .. phase, tool.style.reveal)\n'
                      '  end', named_caption))
    progress_manifest = json.loads((progress_pack / "manifest.json").read_text(encoding="utf-8"))
    progress_manifest["views"]["update"] = {"script": "update.lua"}
    progress_manifest["views"]["route"] = {
        "script": "route.lua", "replaces": "hacker-elite:progress-panel-policy-route",
    }
    progress_route = '''local function empty() return "" end
return {
  open = empty,
  compose = empty,
  handle = function(program)
    assert(program == "Proxy_Disable")
    return "software-progress-reload:update"
  end,
}
'''
    (progress_pack / "route.lua").write_text(progress_route, encoding="utf-8")
    progress_manifest["views"]["captions"] = {
        "script": "captions.lua", "replaces": "hacker-elite:progress-panel-caption-requirements",
    }
    progress_update = '''return {
  handle = function()
    host.set_width(%d)
    return "updated"
  end,
}
'''
    (progress_pack / "update.lua").write_text(progress_update % 111, encoding="utf-8")
    progress_manifest["views"]["palette"] = {
        "script": "palette.lua", "replaces": "hacker-elite:progress-panel-palette",
    }
    progress_palette = '''local function empty() return "" end
local function compose(program)
  assert(program == "Proxy_Disable")
  host.border_outline(1.0, 1.0, 0.0, 1.0)
  host.border_opacity(255)
  host.progress_fill(-1, 0.0, 1.0, 1.0, 1.0, 0.0, 1.0, 1.0, 1.0)
  host.progress_fill(0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0, 0.0, 1.0)
  return "palette"
end
return { open = empty, compose = compose, handle = empty }
'''
    (progress_pack / "palette.lua").write_text(progress_palette, encoding="utf-8")
    (progress_pack / "captions.lua").write_text('''return {
  open = function() return "caption-requirements" end,
  compose = function(program)
    assert(program == "Proxy_Disable")
    host.require_caption("updated")
    return "caption-requirements"
  end,
  handle = function(state) return state end,
}
''', encoding="utf-8")
    for name, source in (
        ("moved", moved),
        ("bad", moved.replace('return "window"', 'error("fixture progress layout rejection")')),
        ("missing-caption", moved.replace(named_caption, '')),
    ):
        progress_manifest["views"]["window"]["script"] = name + ".lua"
        write_json(progress_pack / (name + ".json"), progress_manifest)
        (progress_pack / (name + ".lua")).write_text(source, encoding="utf-8")
    progress_manifest["views"]["window"]["script"] = "moved.lua"
    for name, layers in (
        ("progress-under-border", "icon progress border caption close"),
        ("invalid-layers", "icon progress border caption progress"),
    ):
        progress_manifest["views"]["layers"] = {
            "script": name + ".lua", "replaces": "hacker-elite:progress-panel-layers",
        }
        (progress_pack / (name + ".lua")).write_text(
            'return {order = function(program) assert(program == "Proxy_Disable"); return "%s" end}' % layers,
            encoding="utf-8")
        write_json(progress_pack / (name + ".json"), progress_manifest)
    del progress_manifest["views"]["layers"]
    for name, clip_width in (("caption-placement", 5), ("invalid-caption-placement", 100)):
        progress_manifest["views"]["placement"] = {
            "script": name + ".lua", "replaces": "hacker-elite:progress-panel-caption-placement",
        }
        (progress_pack / (name + ".lua")).write_text(f"""return {{
  open = function() return "" end,
  handle = function() return "" end,
  compose = function(program, width, height)
    assert(program == "Proxy_Disable" and width == 120 and height == 13)
    host.place_caption(30, 9, 30, 0, {clip_width}, height, true)
    return "caption-placement"
  end,
}}
""", encoding="utf-8")
        write_json(progress_pack / (name + ".json"), progress_manifest)
    del progress_manifest["views"]["placement"]
    progress_manifest["views"]["update"]["script"] = "invalid-update.lua"
    (progress_pack / "invalid-update.lua").write_text("return {}", encoding="utf-8")
    write_json(progress_pack / "invalid-update.json", progress_manifest)
    progress_manifest["views"]["update"]["script"] = "update.lua"
    progress_manifest["views"]["route"]["script"] = "missing-update-route.lua"
    (progress_pack / "missing-update-route.lua").write_text(
        progress_route.replace("software-progress-reload:update", "software-progress-reload:missing"),
        encoding="utf-8")
    write_json(progress_pack / "missing-update-route.json", progress_manifest)
    progress_manifest["views"]["route"]["script"] = "route.lua"
    progress_manifest["views"]["palette"]["script"] = "invalid-palette.lua"
    (progress_pack / "invalid-palette.lua").write_text(
        progress_palette.replace("progress_fill(0,", "progress_fill(1,"), encoding="utf-8")
    write_json(progress_pack / "invalid-palette.json", progress_manifest)
    progress_manifest["views"]["palette"]["script"] = "palette.lua"
    progress_input = '''local function empty() return "" end
local function compose(program)
  assert(program == "Proxy_Disable")
  host.on_release("primary", "%s")
  return "input"
end
return { open = empty, compose = compose, handle = empty }
'''
    for name, command in (("ignore-close", "start"), ("invalid-input", "unknown"), ("select-on-primary", "select")):
        progress_manifest["views"]["input"] = {
            "script": name + ".lua", "replaces": "hacker-elite:progress-panel-input",
        }
        (progress_pack / (name + ".lua")).write_text(progress_input % command, encoding="utf-8")
        write_json(progress_pack / (name + ".json"), progress_manifest)
    progress_manifest["views"]["input"]["script"] = "mixed-work.lua"
    (progress_pack / "mixed-work.lua").write_text(
        (progress_input % "start").replace('  return "input"', '  host.on_release("close", "select")\n  return "input"'),
        encoding="utf-8")
    write_json(progress_pack / "mixed-work.json", progress_manifest)
    invalid_dispatch = json.loads((progress_pack / "moved.json").read_text(encoding="utf-8"))
    invalid_dispatch["views"]["dispatch"] = {
        "script": "invalid-dispatch.lua", "replaces": "hacker-elite:progress-panel-dispatch",
    }
    (progress_pack / "invalid-dispatch.lua").write_text('''return {handle = function(_, blocked, close, work)
  if not blocked and close and work ~= "" then
    host.enqueue("close")
    host.enqueue("close")
  end
  return "dispatch"
end}
''', encoding="utf-8")
    write_json(progress_pack / "invalid-dispatch.json", invalid_dispatch)
    invalid_effects = json.loads((progress_pack / "moved.json").read_text(encoding="utf-8"))
    invalid_effects["views"]["effects"] = {
        "script": "invalid-effects.lua", "replaces": "hacker-elite:progress-panel-effects",
    }
    (progress_pack / "invalid-effects.lua").write_text('''local function empty() return "" end
return {open = empty, compose = empty, handle = function() return "motion" end}
''', encoding="utf-8")
    write_json(progress_pack / "invalid-effects.json", invalid_effects)
    shutil.copyfile(progress_pack / "moved.json", progress_pack / "manifest.json")
    for name, frame, preparation in (
        ("invalid-frame", "stacking", ""),
        ("invalid-preparation", "file-tools", "hud-header"),
        ("alternate-services", "file-tools", "voice-analysers"),
    ):
        services = json.loads((progress_pack / "moved.json").read_text(encoding="utf-8"))
        services["views"]["services"] = {
            "script": f"{name}.lua", "replaces": "hacker-elite:progress-panel-services",
        }
        (progress_pack / f"{name}.lua").write_text(f'''return {{select = function(kind)
  assert(kind == "proxy-disable")
  host.services("{frame}", "{preparation}")
  return nil
end}}
''', encoding="utf-8")
        write_json(progress_pack / f"{name}.json", services)
    alternate = json.loads((progress_pack / "alternate-services.json").read_text(encoding="utf-8"))
    alternate["views"]["program"] = {
        "script": "program.lua", "replaces": "hacker-elite:progress-panel-program",
    }
    (progress_pack / "program.lua").write_text(
        'return {select = function(kind) assert(kind == "proxy-disable"); return "Field_Proxy" end}',
        encoding="utf-8")
    definitions = alternate["view_modules"]["progress_panel_definitions"]
    source = (progress_pack / definitions["script"]).read_text(encoding="utf-8")
    definitions["script"] = "alternate-definitions.lua"
    (progress_pack / definitions["script"]).write_text(
        source.replace("Proxy_Disable", "Field_Proxy"), encoding="utf-8")
    for view in ("window", "route", "captions", "palette"):
        declaration = alternate["views"][view]
        source = (progress_pack / declaration["script"]).read_text(encoding="utf-8")
        declaration["script"] = f"alternate-{view}.lua"
        source = source.replace("Proxy_Disable", "Field_Proxy")
        if view == "window":
            source = source.replace('control("title", 254,', 'control("title", 242,')
        if view == "route":
            source = source.replace("software-progress-reload:update", "software-progress-reload:alternate-update")
        (progress_pack / declaration["script"]).write_text(source, encoding="utf-8")
    alternate["views"]["alternate-update"] = {"script": "alternate-update.lua"}
    (progress_pack / "alternate-update.lua").write_text(progress_update % 103, encoding="utf-8")
    alternate["views"]["input"] = {
        "script": "alternate-input.lua", "replaces": "hacker-elite:progress-panel-input",
    }
    alternate_input = (progress_input % "start").replace("Proxy_Disable", "Field_Proxy")
    alternate_input = alternate_input.replace('  return "input"', '  host.on_release("close", "close")\n  return "input"')
    (progress_pack / "alternate-input.lua").write_text(alternate_input, encoding="utf-8")
    write_json(progress_pack / "alternate-program.json", alternate)

    alternate["views"]["alternate-update"]["script"] = "negative-update.lua"
    (progress_pack / "negative-update.lua").write_text(progress_update % -24, encoding="utf-8")
    write_json(progress_pack / "negative-update.json", alternate)
    caption_only = json.loads((progress_pack / "alternate-program.json").read_text(encoding="utf-8"))
    caption_only["views"]["effects"] = {
        "script": "caption-only-effects.lua", "replaces": "hacker-elite:progress-panel-effects",
    }
    (progress_pack / "caption-only-effects.lua").write_text('''local function empty() return "" end
return {open = empty, compose = empty, handle = function(kind, program)
  assert(kind == "proxy-disable" and program == "Field_Proxy")
  return ""
end}
''', encoding="utf-8")
    caption_only["views"]["alternate-update"]["script"] = "caption-only-update.lua"
    (progress_pack / "caption-only-update.lua").write_text(
        'return {handle = function() return "title" end}', encoding="utf-8")
    write_json(progress_pack / "caption-only.json", caption_only)
    alternate["views"]["alternate-update"]["script"] = "alternate-update.lua"

    alternate["views"]["program"]["script"] = "bad-program.lua"
    (progress_pack / "bad-program.lua").write_text('return {select = function() return "bad key" end}', encoding="utf-8")
    write_json(progress_pack / "bad-program.json", alternate)

    keep_open = view_pack(root, manifest["version"], "software-task-keep-open", router, modules=router_modules)
    (keep_open / "layout.lua").write_text(router_source.replace(
        prefix, prefix + '''  if phase == "close" and capability ~= "revelation-tracker" then return capability end
  if phase == "focus" and capability ~= "revelation-tracker" then return capability end
'''), encoding="utf-8")

    deferred = '''  if capability == "revelation-tracker" then
    if phase == "launch" then return capability end
    if phase == "reopen" and not visible then
      host.command("show", "software-tracker-route:tracker")
      return capability
    end
  end
'''
    invalid = '''  if capability == "revelation-tracker" then
    host.command("show", "")
    return capability
  end
'''
    for name, script, override in (
        ("software-tracker-route", router_source.replace(prefix, prefix + deferred), True),
        ("software-tracker-invalid-route", router_source.replace(prefix, prefix + invalid), False),
    ):
        messages = {"clear": message("Network clear")} if override else None
        folder = view_pack(root, manifest["version"], name, router, messages, modules=router_modules)
        (folder / "layout.lua").write_text(script, encoding="utf-8")
        if override:
            route_pack = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
            route_pack["views"]["tracker"] = {"script": "tracker.lua"}
            write_json(folder / "manifest.json", route_pack)
            (folder / "tracker.lua").write_text(custom.replace("software-tracker-view:", name + ":"), encoding="utf-8")
    shutil.copytree(tests / "fixtures/view-packs/quick-launch", root / "software-quick")
    menu = (base / manifest["views"]["software-launcher"]["script"]).read_text(encoding="utf-8")
    modules = {"installed_software": base / manifest["view_modules"]["installed_software"]["script"]}
    for name, notice in (
        ("software-feedback", 'host.notice("software-feedback:title", key .. "unavailable.body")'),
        ("software-feedback-silent", ""),
    ):
        folder = view_pack(root, manifest["version"], name, "software-launcher",
                           {"title": message("Launch declined by pack")} if notice else None, modules=modules)
        (folder / "layout.lua").write_text(
            menu.replace("launch_feedback(outcome)", "launch_feedback(outcome, title, version)")
                .replace('host.notice(key .. "unavailable.title", key .. "unavailable.body")',
                         'assert(title == "Unknown_App" and version == 1)\n    ' + notice),
            encoding="utf-8",
        )
    invalid_candidate = view_pack(root, manifest["version"], "software-invalid-candidate",
                                  "software-launcher", modules=modules)
    (invalid_candidate / "layout.lua").write_text(
        menu.replace("item_with_launch(index, candidates[i]", "item_with_launch(index, index"),
        encoding="utf-8",
    )
    routing = view_pack(root, manifest["version"], "software-reload-routing", "desktop-reload")
    (routing / "layout.lua").write_text('''local function empty() return "" end
    return {
      open = empty,
      compose = empty,
      handle = function(shift)
        if shift then return "task" end
        return "header"
      end,
    }
    ''', encoding="utf-8")
    reload_pack = root / "software-reload"
    shutil.copytree(base, reload_pack)
    locale_path = reload_pack / "locales/en.json"
    locale = json.loads(locale_path.read_text(encoding="utf-8"))
    labels = locale["messages"]
    labels["desktop.software.program.file_copier"] = replace_text(
        labels["desktop.software.program.file_copier"], "Copier")
    write_json(locale_path, locale)
    for name, source in (
        ("view-label-choice", 'return {select = function(_, _, view) return view and "view" or "file" end}'),
        ("bad-label-choice", 'return {select = function() return "missing" end}'),
    ):
        (root / (name + ".lua")).write_text(source, encoding="utf-8")
    launcher = reload_pack / "src/ui/widgets/software_launcher.lua"
    original = launcher.read_text(encoding="utf-8")
    edited = original.replace('"hud_software "', '"edited_software "').replace('"hud_version "', '"edited_version "')
    edited = edited.replace('"edited_version ", 120,', '"edited_version ", 137,')
    rejected = edited.replace(
        "if #copies > 1 then entries",
        'if #copies > 1 then error("Rejected version menu") end\n    if #copies > 1 then entries',
    )
    adjusted = original.replace('"hud_software ", 140,', '"hud_software ", 136,')
    restore = "host.restore_path(true)"
    assert adjusted.count(restore) == 1
    root_only = adjusted.replace(restore, "host.restore_path(false)")
    duplicate_restore = adjusted.replace(restore, "host.restore_path(false); host.restore_path(true)")
    for name, script in (
        ("adjusted", adjusted), ("edited", edited), ("rejected", rejected),
        ("root-only", root_only), ("duplicate-restore", duplicate_restore),
    ):
        (root / (name + ".lua")).write_text(script, encoding="utf-8")
    connection_fixtures(root, base)
    (root / "data").mkdir(exist_ok=True)
    (root / "data/wordlist.txt").write_text("alpha beta gamma\n", encoding="utf-8")
    lookup_art = root / "graphics/software"
    lookup_art.mkdir(exist_ok=True)
    for name, size in (("proxybypass", 32), ("proxy", 12), ("greenlight", 12), ("redlight", 12),
                       ("pause", 12), ("pause_h", 12), ("pause_c", 12)):
        (lookup_art / (name + ".tif")).write_bytes(tiff(size, size, 3, bytes((30, 60, 90)) * size * size))
    for name in ("go", "dec", "log", "lan"):
        (lookup_art / (name + ".tif")).write_bytes(tiff(20, 15, 3, bytes((80, 160, 30)) * 20 * 15))
    for suffix in ("", "_h", "_c"):
        (lookup_art / ("play" + suffix + ".tif")).write_bytes(tiff(15, 15, 3, bytes((80, 160, 30)) * 225))
    (root / "file-utility-del.tif").write_bytes(tiff(20, 15, 3, bytes((160, 80, 30)) * 20 * 15))
    for name in ("close", "close_h", "close_c"):
        image = root / "graphics" / (name + ".tif")
        if not image.exists():
            image.write_bytes(tiff(13, 13, 3, bytes((80, 100, 120)) * 13 * 13))
    for family, color in (("audioon", (40, 80, 100)), ("audiooff", (80, 40, 100))):
        for suffix in ("", "_h", "_c"):
            (lookup_art / (family + suffix + ".tif")).write_bytes(tiff(20, 13, 3, bytes(color) * 260))
    write_gateway_catalog(root)
    layout_images(root)
    for direction in ('up', 'down'):
        for suffix in ('', '_h', '_c'):
            arrow = root / 'graphics' / f'{direction}{suffix}.tif'
            if not arrow.exists():
                arrow.write_bytes(tiff(15, 15, 3, bytes((80, 100, 120)) * 15 * 15))
    (root / "graphics/theme.txt").write_text(
        "NAME: Software fixture\nAUTHOR: Tests\nCOMMENT: Distinct menu states\n"
        "Background 0.1 0.2 0.3\nDefaultText 0 1 0.5\nTitleText 1 0.25 0\n"
        "ButtonNormalA 0.1 0.2 0.3\nButtonNormalB 0.2 0.3 0.4\n"
        "ButtonHighlightedA 0.6 0.2 0.1\nButtonHighlightedB 0.8 0.3 0.2\n"
        "ButtonClickedA 0.2 0.8 0.3\nButtonClickedB 0.1 0.7 0.2\n"
    )
    base_messages = json.loads((base / "locales/en.json").read_text())["messages"]
    for name, entries in [
        ("translation", {"software.market.product.file-copier.name": "Copieur e\u0301"}),
        ("bad-category", {"desktop.software.category.files": "\U0010ffff"}),
        ("bad-tooltip", {"desktop.software.category.files.tooltip": "\U0010ffff"}),
        ("bad-label", {"software.market.product.file-copier.name": "X" * 1024}),
        ("bad-version", {"desktop.software.version": "\U0010ffff {version}"}),
        ("bad-version-row", {"desktop.software.version":
                             "{version,plural,=1 {\U0010ffff} other { v{version,number,::.0 rounding-mode-half-even group-off}}}"}),
        ("bad-notice-title", {"desktop.software.unavailable.title": "\U0010ffff"}),
        ("bad-notice-body", {"desktop.software.unavailable.body": "\U0010ffff {program} {version}"}),
    ]:
        messages = {key: copy.deepcopy(base_messages[key]) for key in entries}
        for key, value in entries.items():
            messages[key] = replace_text(messages[key], value)
        directory = root / ("software-" + name)
        pack, _ = translation_fixture(directory, namespace="hacker-elite", locale="en",
                                       messages=messages, replaces=list(entries))
        pack["requires"].append("messageformat-v1")
        pack["dependencies"]["hacker-elite"] = "0.1.0"
        write_json(directory / "manifest.json", pack)
    for name, feature in [("feature", "desktop-software-v1"), ("target", None)]:
        directory = root / ("software-retired-" + name)
        pack = gameplay_pack(directory)
        pack["dependencies"] = {"hacker-elite": "0.1.0"}
        if feature:
            pack["requires"] += [feature, "messageformat-v1"]
        signatures = {"start": [], "browse": ["string", "integer", "string"],
                      "advance": ["integer", "boolean", "string"], "activate": ["string", "number"],
                      "dismiss": ["string"]}
        pack["behaviors"] = {"old.software": {
            "script": "scripts/software.lua", "state_schema": None,
            "exports": {name: {"function": name, "arguments": arguments, "result": "nil"}
                        for name, arguments in signatures.items()},
        }}
        pack["replacements"] = {"hacker-elite:desktop.software": "old.software"}
        write_json(directory / "manifest.json", pack)
        (directory / "scripts/software.lua").write_text(
            "return {start=function() end, browse=function() end, advance=function() end, activate=function() end, dismiss=function() end}", encoding="utf-8")


def app_checks(app, root, data, base):
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    preferences = root / "software-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, text=True, timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for name, expected in [("feature", "desktop-software-v1"), ("target", "desktop.software")]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("software-retired-" + name))]),
                                cwd=root, capture_output=True, text=True, timeout=40)
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.iterdir()}
    assert_returning_agent_preferences(preferences)
    print("App login startup/close and retired software API rejection passed")


if __name__ == "__main__":
    contract, data, base = (str(Path(a).resolve()) for a in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="hacker élite software ") as directory:
        fixtures(Path(directory), Path(base))
        result = subprocess.run(
            [contract, directory, data, base, str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf")],
            cwd=directory, capture_output=True, encoding="utf-8", timeout=280, check=False,
        )
        assert "software-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        print(result.stderr, end="", file=sys.stderr)
        if result.returncode:
            sys.exit(result.returncode)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(directory), data, base)
