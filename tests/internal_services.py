# SPDX-License-Identifier: GPL-3.0-or-later
"""Connect and authenticate through the real Desktop UserID and menu controls."""
import copy
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time
from statistics import median

from catalog_fixture import message, write_json
from catalog_selection_fixture import translation_fixture
from desktop import fixtures
from gameplay_pack_fixture import behavior_script, gameplay_pack
from log_modifier import deny_target as deny_modifier_target
from log_modifier import replacement as modifier_replacement
from tiff_probe import tiff
from view_fixture import entry_fixture, reload_fixture, view_imports, view_pack


def remote_request_fixtures(root, base, version):
    help_view = """local function handle(state, action)
    if action == "close" then host.command("close", "") end
    if action == "fail" then error("Fixture remote view action failed") end
    return state
end
local function compose()
    local label = "hacker-elite:remote.help.gateways.title"
    host.text("request-close", label, "button", 155, 135, 310, 25, "close", "")
    host.text("request-fail", label, "button", 155, 170, 310, 25, "fail", "")
    return "document"
end
return {open = function() return "document" end, handle = handle, compose = compose}
"""
    return_first = ("gateway-form voice-analysis company-contacts password public-service "
                    "retained-lan view-selection view-command view-return view-errors view-transition "
                    "stock-market account-registration bank-transfer "
                    "console challenge-errors computer-errors computer-continue "
                    "computer-login challenge-choice")
    for name, order in (
        ("remote-requests-default", None),
        ("remote-requests-return-first", return_first),
        ("remote-requests-invalid", "view-return view-return"),
        ("remote-requests-reload", "bundled"),
    ):
        pack = view_pack(root, version, name, "help")
        (pack / "layout.lua").write_text(help_view, encoding="utf-8")
        if order is None:
            continue
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        manifest["views"]["requests"] = {
            "script": "order.lua",
            "replaces": "hacker-elite:desktop-remote-requests",
        }
        write_json(manifest_path, manifest)
        if order == "bundled":
            shutil.copyfile(base / "src/app/desktop/remote_requests.lua", pack / "order.lua")
        else:
            (pack / "order.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")


def task_attachment_fixtures(root, base, model):
    version = model["version"]
    for name, action in (("task-attachment-news", "keep"), ("task-attachment-invalid", "unknown")):
        pack = view_pack(root, version, name, "desktop-task-view-attachment")
        (pack / "layout.lua").write_text(f"""
return {{attach = function(kind, handoff, operation)
    if kind == "remote-view" and operation == "menu" then return "{action}" end
    if kind == "remote-view" and operation == "news.read" then return "attach" end
    return "keep"
end}}
""", encoding="utf-8")

    pack = view_pack(root, version, "task-attachment-deferred", "desktop-task-attachment-lifecycle")
    (pack / "layout.lua").write_text("""
return {admit = function(phase, count)
    return phase ~= "service" or count < 2
end}
""", encoding="utf-8")

    for name, extra in (("task-attachment-selection", ""), ("task-attachment-duplicate", "host.attach_task(index)")):
        pack = view_pack(root, version, name, "desktop-task-attachment-selection")
        (pack / "layout.lua").write_text(f"""
return {{select = function(count)
    for index = count, 1, -1 do
        if host.task_kind(index) == "ip-lookup" and not host.task_visible(index) then
            host.attach_task(index)
            {extra}
            break
        end
    end
    return nil
end}}
""", encoding="utf-8")

    layout = view_pack(root, version, "task-attachment-reload", "ip-lookup-window")
    original = (base / model["views"]["ip-lookup-window"]["script"]).read_text(encoding="utf-8")
    assert original.count("510, 445") == 1
    (layout / "layout.lua").write_text(original, encoding="utf-8")
    (layout / "moved.lua").write_text(original.replace("510, 445", "530, 445"), encoding="utf-8")
    manifest = json.loads((layout / "manifest.json").read_text(encoding="utf-8"))
    manifest["views"]["window"]["script"] = "moved.lua"
    write_json(layout / "moved.json", manifest)

    router = "task-window-routing"
    routes = (base / model["views"][router]["script"]).read_text(encoding="utf-8")
    entry = "local function handle(capability, phase, visible, following, running, device_kind)\n"
    for name, policy in (
        ("task-attachment-route", """
  if capability == "ip-lookup" and host.attaching and host.attaching() then return capability end
"""),
        ("task-attachment-legacy-router", """
  if capability == "ip-lookup" and not visible then
    if phase == "launch" or phase == "reopen" then
      host.command("show", "hacker-elite:ip-lookup-window")
    end
    return capability
  end
"""),
    ):
        pack = view_pack(root, version, name, router,
                         modules=view_imports(base, model, router))
        assert entry in routes
        (pack / "layout.lua").write_text(routes.replace(entry, entry + policy, 1), encoding="utf-8")


def variants(root, base, test_machine=False):
    entry_failure, _ = translation_fixture(root / "logs-entry-failure", namespace="hacker-elite", locale="en",
        messages={"remote.logs.header.action":message("private-heading-marker\ninvalid")}, replaces=["remote.logs.header.action"])
    bad,_=translation_fixture(root / "logs-deleter-bad-caption", namespace="hacker-elite", locale="en",
        messages={"log-deleter.ui.status.removing":message("private-deletion-caption-marker\ninvalid")}, replaces=["log-deleter.ui.status.removing"])
    bad["dependencies"]={"hacker-elite":json.loads((base/"manifest.json").read_text())["version"]}
    write_json(root / "logs-deleter-bad-caption/manifest.json",bad)
    bad_recovery,_=translation_fixture(root / "logs-undeleter-bad-caption", namespace="hacker-elite", locale="en",
        messages={"log-undeleter.ui.status.recovering":message("private-recovery-caption-marker\ninvalid")}, replaces=["log-undeleter.ui.status.recovering"])
    bad_recovery["dependencies"]={"hacker-elite":json.loads((base/"manifest.json").read_text())["version"]}
    write_json(root / "logs-undeleter-bad-caption/manifest.json",bad_recovery)
    model=json.loads((base / "manifest.json").read_text())
    for name in ("logs-deleter-replacement-bad-caption", "logs-deleter-notice-failure-bad-caption"):
        pack = view_pack(root, model["version"], name, "task-failure-notice", {
            "title": "Deletion paused",
            "body": "Review the saved log before retrying.",
        })
        finish = 'error("private-task-notice-marker")' if "notice-failure" in name else 'return "notice"'
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
return {{open = empty, compose = empty, handle = function(code, reference)
    assert(code:sub(1, 12) == "log-deleter." and reference:sub(1, 3) == "HE-")
    host.notice("{name}:title", "{name}:body")
    {finish}
end}}
""", encoding="utf-8")
    if not test_machine:
        remote_request_fixtures(root, base, model["version"])
        task_attachment_fixtures(root, base, model)
    for tool in ("log-deleter", "log-undeleter"):
        target = tool + "-window"
        panel = view_pack(root, model["version"], tool + "-layout", target, {
            "title": {
                "format": "icu-mf1",
                "text": "Tool panel v{version,number,::.0 rounding-mode-half-even group-off}",
                "arguments": {"version": "number"},
            },
            "finished": message("Work ready"),
        }, modules={
            name: base / model["view_modules"][name]["script"]
            for name in model["views"][target]["imports"]
        })
        manifest = json.loads((panel / "manifest.json").read_text())
        manifest["requires"].append("messageformat-v1")
        manifest["views"]["travel"] = {
            "script": "travel.lua", "replaces": "hacker-elite:file-tool-travel",
        }
        write_json(panel / "manifest.json", manifest)
        duration = 400 if tool == "log-deleter" else 200
        (panel / "travel.lua").write_text(f'''local function empty()
    return ""
end

local function compose(capability, title_x, title_y, border_x, border_y, progress_x, progress_y, close_x, close_y)
    assert(capability == "{tool}")
    host.move_duration({duration})
    host.move_offset("border", border_x - title_x - 4, border_y - title_y + 3)
    host.move_offset("progress", progress_x - title_x + 50, progress_y - title_y + 10)
    host.move_offset("close", close_x - title_x, close_y - title_y)
    return "travel"
end

return {{open = empty, handle = empty, compose = compose}}
''', encoding="utf-8")
        explicit_duration = "\n        host.move_duration(200)" if tool == "log-deleter" else ""
        source = (base / model["views"][target]["script"]).read_text()
        (panel / "layout.lua").write_text(
            source.replace('{"finished", 50},', '{"ready", 50},'))
        widget = panel / "file_tool_window.lua"
        widget.write_text(widget.read_text()
            .replace("return workCaption(version, previous, phase, outcome, slot, previousCursor, cursor, extent)",
                     "local recipe = workCaption(version, previous, phase, outcome, slot, previousCursor, cursor, extent)\n"
                     '            return recipe == "status.finished" and "status.ready" or recipe')
            .replace('"software/log.tif"', '"software/log-alternate.tif"')
            .replace("            updateProgress(slot, previousCompleted, completed)",
                     "            if completed == required then updateProgress(slot, previousCompleted, completed) end")
            .replace("        controls()", '''        controls()
        host.border("normal", 0.45, 0.1, 0.1, 0.95, 0.1, 0.1)
        host.border("hover", 0.1, 0.45, 0.1, 0.1, 0.95, 0.1)
        host.border("pressed", 0.1, 0.1, 0.45, 0.1, 0.1, 0.95)
        host.border_outline(1.0, 0.0, 1.0)
        host.progress_fill(0, 1.0, 0.0, 0.0, 1.0, 0.0, 1.0, 0.0, 1.0)''')
            .replace("        targetControls()",
                     '        targetControls()\n        host.version_tooltip("title", "' + tool + '-layout:title")'
                     + explicit_duration)
            .replace('host.caption(key, ui .. key, phase[2])',
                     'host.caption(key, key == "status.ready" and "' + tool + '-layout:finished" or ui .. key, phase[2])')
            .replace('120, 15, "select"', '150, 15, "select"')
            .replace('120, 13, "select"', '150, 13, "select"')
            .replace('405, 450, 13, 13', '435, 450, 13, 13')
            .replace('"close", 140, 1', '"close", 170, 1'))
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/log_tool_window.lua", root / "log_tool_window.lua")
    target = "password-panel"
    panel = view_pack(root, model["version"], "password-panel", target, {
        "waiting": message("Choose a panel"),
    })
    source = (base / model["views"][target]["script"]).read_text()
    legacy_chrome = """
  host.control("body", prefix .. suffix, "focus", word_list and catalog .. "title" or catalog .. "body.tooltip")
  host.control("title", prefix .. "_fill" .. suffix, "", "")
  host.control("close", prefix .. "_close" .. suffix, "close", catalog .. "close.tooltip")
  host.close_images("close.tif", "close_h.tif", "close_c.tif", 85)
"""
    first_control = source.index("  host.region(")
    first_label = source.index("  host.labels(")
    legacy = (source[:first_control] + legacy_chrome + source[first_label:]).replace(
        "local rows = (...).password_panel_rows\n\n", ""
    ).replace("rows.place(slots, ", "host.rows(")
    (panel / "layout.lua").write_text(
        legacy.replace('local x, y = 245, 375', 'local x, y = 225, 375')
        .replace('breaker .. "waiting"', '"password-panel:waiting"')
        .replace('host.lock_cue("done.wav", 25)', 'host.lock_cue("done.wav", 40)')
    )
    reload_panel = view_pack(root, model["version"], "password-view-reload", target,
                             modules=view_imports(base, model, target))
    reload_manifest = json.loads((reload_panel / "manifest.json").read_text(encoding="utf-8"))
    moved = source.replace("local x, y = 245, 375", "local x, y = 225, 375")
    for name, layout in (
        ("moved", moved),
        ("bad", moved.replace('return "window"\nend\n\nreturn', 'error("fixture password layout rejection")\nend\n\nreturn')),
        ("bad-art", moved.replace('"close_h.tif"', '"missing-password-close.tif"')),
        ("missing-cell", moved.replace("rows.place(slots,", "rows.place(slots - 1,")),
        ("outside-cell", moved.replace("columns, 25, 30, 25)", "columns, 25, 30, 1024)")),
    ):
        reload_manifest["views"]["window"]["script"] = name + ".lua"
        write_json(reload_panel / (name + ".json"), reload_manifest)
        (reload_panel / (name + ".lua")).write_text(layout, encoding="utf-8")
    shutil.copyfile(reload_panel / "moved.json", reload_panel / "manifest.json")
    for name, policy in (
        ("hide-work", """return {select = function(phase, dictionary, targeted)
          if phase == "work" then return "waiting" end
          if dictionary and targeted then return "dictionary" end
          if phase == "target" then return "retain" end
          if phase == "reload-visible" then return "reflow" end
          return "waiting"
        end}"""),
        ("bad-display", 'return {select = function() return "reflow" end}'),
    ):
        replacement = json.loads((reload_panel / "moved.json").read_text(encoding="utf-8"))
        replacement["views"]["display"] = {"script": name + ".lua", "replaces": "hacker-elite:password-panel-display"}
        (reload_panel / (name + ".lua")).write_text(policy, encoding="utf-8")
        write_json(reload_panel / (name + ".json"), replacement)
    for name, decision in (("ignore-close", 'focus and "focus" or ""'), ("bad-input", '"unknown"')):
        replacement = json.loads((reload_panel / "moved.json").read_text(encoding="utf-8"))
        replacement["views"]["input"] = {"script": name + ".lua", "replaces": "hacker-elite:password-panel-input"}
        (reload_panel / (name + ".lua")).write_text(
            f"return {{select = function(focus) return {decision} end}}", encoding="utf-8")
        write_json(reload_panel / (name + ".json"), replacement)
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/password_panel.lua", root / "password_panel.lua")
    if test_machine:
        for name, invalid in [("authentication-cue", False), ("authentication-bad-cue", True)]:
            audio = view_pack(root, model["version"], name, "authentication-audio")
            invalid_cue = 'host.play("fixture-login.wav", 101)' if invalid else ""
            (audio / "layout.lua").write_text(f'''local function empty() return "" end
            local function handle(method, site)
              assert(method == "userid" and site == "test", "Expected the Test Machine UserID cue")
              host.play("fixture-login.wav", 40)
              {invalid_cue}
              return ""
            end
            return {{open = empty, compose = empty, handle = handle}}
            ''', encoding="utf-8")
        for name, destination in [("userid-files", "files"), ("userid-incompatible", "challenges")]:
            landing = view_pack(root, model["version"], name, "userid-landing")
            (landing / "layout.lua").write_text(f'''local function empty() return "" end
            local function handle(site, ...)
              local allowed = {{}}
              for _, choice in ipairs({{...}}) do allowed[choice] = true end
              assert(site == "test" and allowed["main-menu"] and allowed.files and not allowed.challenges)
              return "{destination}"
            end
            return {{open = empty, compose = empty, handle = handle}}
            ''', encoding="utf-8")
        for name, options in (("userid-options-files", "files main-menu"),
                              ("userid-options-invalid", "main-menu challenges")):
            landing = view_pack(root, model["version"], name, "userid-landing-options")
            (landing / "layout.lua").write_text(f'''local function empty() return "" end
            return {{open = empty, compose = empty, handle = function(site)
              assert(site == "test")
              return "{options}"
            end}}
            ''', encoding="utf-8")
        reload_pack = root / "userid-reload"
        reload_pack.mkdir()
        manifest = json.loads((root / "userid-files/manifest.json").read_text())
        manifest["id"] = reload_pack.name
        manifest["views"] = {"cue": {"script": "cue.lua"}}
        write_json(reload_pack / "manifest.json", manifest)
        manifest["views"]["cue"]["replaces"] = "hacker-elite:authentication-audio"
        for variant, provider in (("invalid", "userid-incompatible"), ("routes", "userid-files")):
            script = variant + ".lua"
            shutil.copyfile(root / provider / "layout.lua", reload_pack / script)
            manifest["views"]["landing"] = {"script": script, "replaces": "hacker-elite:userid-landing"}
            write_json(reload_pack / f"{variant}.json", manifest)
        shutil.copyfile(root / "authentication-cue/layout.lua", reload_pack / "cue.lua")
        for name, operation in (("menu-route-choice", "test.menu.shortcuts"), ("menu-route-mismatch", "company.menu")):
            route = view_pack(root, model["version"], name, "remote-menu-route")
            (route / "layout.lua").write_text(f"""
local function handle(site, admin)
    assert(site == "test" and not admin)
    return "{operation}"
end
return {{handle = handle}}
""", encoding="utf-8")
        for name, operation, target in (
            ("menu-child-files", "console.open", "files.list"),
            ("menu-child-rejected", "files.list", "stocks.browse"),
        ):
            child = view_pack(root, model["version"], name, "remote-menu-child")
            (child / "layout.lua").write_text(f"""
local function handle(site, admin, operation, ...)
    local allowed = {{}}
    for _, choice in ipairs({{...}}) do allowed[choice] = true end
    assert(site == "test" and not admin and operation == "{operation}")
    assert(allowed["files.list"] and allowed["console.open"] and not allowed["stocks.browse"])
    return "{target}"
end
return {{handle = handle}}
""", encoding="utf-8")
        for mode, handoff in (("keep", "keep"), ("invalid", "unknown")):
            child_map = view_pack(root, model["version"], "menu-child-map-" + mode, "remote-child-map-handoff")
            (child_map / "layout.lua").write_text(f"""
local function handle(site, admin, child)
    assert(site == "test" and not admin and child == "files.list")
    return "{handoff}"
end
return {{handle = handle}}
""", encoding="utf-8")
        child = view_pack(root, model["version"], "menu-child-hide-console", "remote-menu-child-eligibility")
        (child / "layout.lua").write_text("""
local function handle(site, admin, operation, ...)
    local offered = {}
    for _, child in ipairs({...}) do offered[child] = true end
    assert(site == "test" and not admin)
    assert(offered["console.open"] and offered["files.list"])
    return "files.list"
end
return {handle = handle}
""", encoding="utf-8")
        entry = model["entry"]
        modules = {name: base / model["view_modules"][name]["script"] for name in entry["imports"]}
        shortcuts = view_pack(root, model["version"], "menu-route-entry", "entry", modules=modules)
        source = (base / entry["script"]).read_text(encoding="utf-8")
        source = source.replace(
            '    if menus[operation] then return menu end',
            '    if operation == "test.menu.shortcuts" or menus[operation] then return menu end',
        ).replace(
            '    if operation == "startup" then',
            '    if operation == "test.menu.shortcuts" and kind == "key" and key == "Space" then return "files" end\n'
            '    if operation == "startup" then',
        )
        (shortcuts / "layout.lua").write_text(source, encoding="utf-8")
        denied = root / "userid-files-denied"
        manifest = gameplay_pack(denied)
        manifest["id"] = "userid-files-denied"
        manifest["requires"].append("world-authentication-v10")
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        declaration = copy.deepcopy(model["behaviors"]["world.authentication"])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"] = {"authentication": declaration}
        manifest["replacements"] = {"hacker-elite:world.authentication": "authentication"}
        write_json(denied / "manifest.json", manifest)
        source = behavior_script(base, "world.authentication").read_text()
        (denied / "scripts/flow.lua").write_text(source.replace(
            "        local threshold",
            '        if operation == "files.list" then return false end\n        local threshold',
            1,
        ), encoding="utf-8")
        observer = "software.trace-tracker"
        original = (base / model["behaviors"][observer]["script"]).read_text()
        for name, script in (
            ("tracker-replacement", original.replace('"percentage", 100 * cursor // (size - 1)', '"seconds", 42')),
            ("tracker-rule-failure", original.replace('"percentage", 100 * cursor // (size - 1)', '"unknown", 42')),
        ):
            folder = root / name
            replacement = gameplay_pack(folder)
            replacement["id"] = name
            replacement["requires"].append("trace-tracker-v1")
            replacement["dependencies"] = {"hacker-elite": model["version"]}
            rule = copy.deepcopy(model["behaviors"][observer])
            rule["script"] = "scripts/observe.lua"
            replacement["behaviors"] = {"observer": rule}
            replacement["replacements"] = {f"hacker-elite:{observer}": "observer"}
            write_json(folder / "manifest.json", replacement)
            (folder / rule["script"]).write_text(script)
        target = "trace-tracker-window"
        pack = view_pack(root, model["version"], "trace-reload", target)
        trace_manifest = json.loads((pack / "manifest.json").read_text())
        active = (base / model["views"][target]["script"]).read_text()
        moved = (active.replace("909, 753, 500", "869, 740, 600")
                 .replace('13, 13, 85, "close"', '13, 13, 85, "dismiss"')
                 .replace('local actions = {close = "close"', 'local actions = {dismiss = "close"')
                 .replace("0.7, 0.5)", "0.7, 1.0)")
                 .replace("signal_style(100, 0.8, 0.7)", "signal_style(2147483647, 0.6, 0.2)")
                 .replace("tracebleep.wav", "trace-reload.wav"))
        rejected = moved.replace('"close.tif"', '"missing-tracker-reload.tif"')
        invalid_signal = moved.replace("2147483647, 0.6", "2147483647, 1.2")
        legacy = active.replace('audio = "set-audio"', 'audio = "toggle-audio"')
        legacy = legacy.replace("  host.signal_style(100, 0.8, 0.7)\n", "")
        for name, script in (("original", legacy), ("moved", moved), ("rejected", rejected),
                             ("invalid-signal", invalid_signal)):
            trace_manifest["views"]["window"]["script"] = f"{name}.lua"
            write_json(pack / f"{name}.json", trace_manifest)
            (pack / f"{name}.lua").write_text(script)
        shutil.copyfile(pack / "original.json", pack / "manifest.json")
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/trace_tracker_reload.lua",
                        root / "trace_tracker_reload.lua")
    reload_fixture(root, "shortcuts", routing=True)
    if test_machine:
        child = view_pack(root, model["version"], "menu-list-routes", "remote-menu-child")
        (child / "layout.lua").write_text("""
local function handle(site, admin, operation, ...)
    assert(site == "test" and not admin)
    local offered = {}
    for _, adapter in ipairs({...}) do offered[adapter] = true end
    local adapter = offered["logs.read"] and operation or "logs.read"
    return adapter .. " " .. adapter .. ".fixture"
end
return {handle = handle}
""", encoding="utf-8")
        preview = root / "shortcuts"
        manifest = json.loads((preview / "routing.json").read_text())
        entry = Path(manifest["views"]["routes"]["script"])
        manifest["view_modules"]["menu_entry"] = {"script": entry.as_posix()}
        manifest["views"]["routes"]["imports"] = ["menu_entry"]
        routes = """
local menu = (...).menu_entry

local lists = {
    ["files.list.fixture"] = {"files.list", "files", "remote-files", "file-server"},
    ["logs.read.fixture"] = {"logs.read", "logs", "remote-logs", "other"},
}
return {
    open = function(operation)
        local route = lists[operation]
        if not route then return menu.open(operation) end
        host.adapter(route[1])
        host.collection(route[2])
        return "hacker-elite:" .. route[3]
    end,
    handle = function(operation, kind, key)
        if kind == "action" then return key end
        if not lists[operation] then return menu.handle(operation, kind, key) end
        return kind == "key" and key == "F9" and "escape" or ""
    end,
    compose = function(operation, role)
        local route = lists[operation]
        return route and route[4] or menu.compose(operation, role)
    end,
}
"""
        for variant, layout in (
            ("lists", routes),
            ("wrong-list-adapter", routes.replace('{"files.list", "files"', '{"logs.read", "files"')),
        ):
            script = entry.with_name(variant + ".lua")
            (preview / script).write_text(layout, encoding="utf-8")
            manifest["views"]["routes"]["script"] = script.as_posix()
            write_json(preview / (variant + ".json"), manifest)
    if not test_machine:
        bad, _ = translation_fixture(root / "rankings-bad-caption", namespace="hacker-elite", locale="en",
            messages={"remote.internal.rankings.title": message("\U0010ffff")}, replaces=["remote.internal.rankings.title"])
        bad["dependencies"] = {"hacker-elite": model["version"]}
        write_json(root / "rankings-bad-caption/manifest.json", bad)
        reload_fixture(root, "podium")
        reload_fixture(root, "switches", routing=True)
        switches = root / "switches"
        bad_route = json.loads((switches / "routing.json").read_text())
        bad_route["views"]["routes"]["script"] = "src/app/missing.lua"
        (switches / "src/app/missing.lua").write_text(
            (switches / "src/app/main.lua").read_text().replace('host.parent("main")', 'host.parent("missing")'))
        write_json(switches / "missing.json", bad_route)
        for name, source in {
            "move": "return { x = 137 }",
            "invalid": "return {",
            "multiple": "return {}, {}",
            "side-effect": 'if host.shape then host.shape("early", "panel", 100, 110, 160, 40, "", "") end return { x = 137 }',
            "loop": "while true do end",
        }.items():
            (root / "shortcuts" / f"{name}.lua").write_text(source)
        reload_fixture(root, "signin", routing=True)
        signin = root / "signin"
        return_policy = json.loads((signin / "replacement.json").read_text())
        view = return_policy["views"]["signin"]
        return_policy["view_modules"] = {"layout": {"script": view["script"]}}
        view.update(script="src/ui/screens/return_policy.lua", imports=["layout"])
        write_json(signin / "return-policy.json", return_policy)
        invalid = json.loads((signin / "routing.json").read_text())
        invalid["views"]["routes"]["script"] = "src/app/invalid.lua"
        write_json(signin / "bad-source.json", invalid)
    else:
        entry_fixture(root, "signin")
        reload_fixture(root, "rejection")
        reload_fixture(root, "greeting", routing=True)
        greeting = root / "greeting"
        wrong_sign_in = json.loads((greeting / "routing.json").read_text())
        view = wrong_sign_in["views"]["greeting"]
        source = (greeting / view["script"]).read_text()
        view["script"] = "src/ui/screens/wrong_sign_in.lua"
        marker = 'host.command("continue", "")'
        assert source.count(marker) == 1
        (greeting / view["script"]).write_text(source.replace(marker, 'host.command("continue", "company.userid")'))
        write_json(greeting / "wrong-sign-in.json", wrong_sign_in)
        invalid = json.loads((greeting / "routing.json").read_text())
        for name, script in (("bad-observation", "invalid"), ("bad-source", "source")):
            invalid["views"]["routes"]["script"] = f"src/app/{script}.lua"
            write_json(greeting / f"{name}.json", invalid)
        shutil.copytree(Path(__file__).parent / "fixtures/view-packs/shop", root / "shop")
        shutil.copyfile(Path(__file__).parent / "lua/scenarios/remote_logs.lua", root / "remote_logs.lua")
        reload_fixture(root, "logbook", routing=True)
        book = root / "logbook"
        reset = json.loads((book / "replacement.json").read_text())
        view = reset["views"]["logbook"]
        source = (book / view["script"]).read_text()
        view["script"] = "src/ui/screens/reset.lua"
        (book / view["script"]).write_text(source.replace("host.anchor(base)", "host.anchor(last)"))
        write_json(book / "reset.json", reset)
    shutil.copytree(Path(__file__).parent / "fixtures/rule-packs/logs-modifier-custom", root / "logs-modifier-custom")
    modifier_replacement(root / "logs-modifier-retained", base, lambda _: 'return {retire = function() return false end}',
                         target="tasks.log-modifier-retire")
    deny_modifier_target(root / "logs-modifier-target-denied", base)
    target = "log-modifier-window"
    modifier_modules = {"file_tool_window": base / "src/ui/tasks/file_tool_window.lua"}
    modifier = view_pack(root, model["version"], "modifier-layout", target, {
        "submit": message("Apply draft"),
        "queued": message("Edit queued"),
        "working": message("Applying draft"),
    }, modules=modifier_modules)
    source = (base / model["views"][target]["script"]).read_text()
    manifest = json.loads((modifier / "manifest.json").read_text())
    manifest["views"]["caption"] = {
        "script": "phase-caption.lua", "replaces": "hacker-elite:log-modifier-phase-caption",
    }
    manifest["views"]["progress"] = {
        "script": "progress.lua", "replaces": "hacker-elite:log-modifier-progress",
    }
    (modifier / "progress.lua").write_text('''local function progress(previous, phase, previous_completed, required, completed)
    if required == 0 then return "reset" end
    if previous == "working" and phase == "working" then
        assert(completed > previous_completed and completed < required)
        return "retain"
    end
    return "update"
end

return {progress = progress}
''', encoding="utf-8")
    (modifier / "phase-caption.lua").write_text('''local function caption(previous, phase, recipe)
    if phase == "working" then
        assert(previous == "editing" and recipe == "status.queued")
        return "status.apply"
    end
    return recipe
end

return {caption = caption}
''', encoding="utf-8")
    caption_routes = '''    host.caption_route("target", "status.target")
    host.caption_route("editing", "status.edit")
    host.caption_route("working", "status.working")
    host.caption_route("finished", "status.finished")
'''
    revised = (source.replace("275, 122, 0x1c1e31", "300, 132, 0x23365a")
               .replace('"from", 82, 12, 176', '"from", 90, 12, 190')
               .replace('ui .. "editor.commit"', '"modifier-layout:submit"')
               .replace('{6, "transfer-to"}, {7, "transfer-from"}', '{7, "transfer-from"}, {6, "transfer-to"}')
               .replace('    editor()\nend', '''    host.caption("status.queued", "modifier-layout:queued", 0)
    host.caption("status.apply", "modifier-layout:working", 0)
''' + caption_routes.replace('("working", "status.working")', '("working", "status.queued")') + '    editor()\nend'))
    legacy_ids = revised.replace("    if host.editor_id then window.editor_ids() end\n", "")
    named_ids = revised.replace("    if host.editor_id then window.editor_ids() end", """    host.editor_id("panel", "fixture-editor")
    host.editor_id("from", "fixture-from")
    host.editor_id("data", "fixture-data")
    host.editor_id("type", "fixture-type")
    host.editor_id("submit", "fixture-submit")""")
    for name, editor in (
        ("replacement", revised),
        ("named-ids", named_ids),
        ("legacy-ids", legacy_ids),
        ("duplicate-id", named_ids.replace('"fixture-data"', '"fixture-from"')),
        ("window-id-conflict", named_ids.replace('"fixture-data"', '"logmodifier_progress"')),
        ("invalid", revised.replace('90, 12, 190', '290, 12, 190')),
        ("missing-route", revised.replace('("working", "status.queued")', '("working", "status.missing")')),
    ):
        manifest["views"]["window"]["script"] = name + ".lua"
        write_json(modifier / (name + ".json"), manifest)
        (modifier / (name + ".lua")).write_text(editor)
    invalid_caption_manifest = json.loads((modifier / "replacement.json").read_text())
    invalid_caption_manifest["views"]["caption"]["script"] = "missing-caption-export.lua"
    write_json(modifier / "missing-caption-export.json", invalid_caption_manifest)
    (modifier / "missing-caption-export.lua").write_text("return {}", encoding="utf-8")
    type_manifest = json.loads((modifier / "replacement.json").read_text())
    reverse_types = """local function empty() return "" end
local function compose(...)
  local order = {...}
  for index, current in ipairs(order) do
    host.next_type(current, order[(index - 2) % #order + 1])
  end
  return "type-cycle"
end
return {open = empty, handle = empty, compose = compose}
"""
    for name, policy in (
        ("reverse-types", reverse_types),
        ("incomplete-types", reverse_types.replace("host.next_type(current, order[(index - 2) % #order + 1])",
                                                    "if current ~= 5 then host.next_type(current, current) end")),
    ):
        type_manifest["views"]["editor-types"] = {
            "script": name + ".lua", "replaces": "hacker-elite:log-modifier-editor-types",
        }
        write_json(modifier / (name + ".json"), type_manifest)
        (modifier / (name + ".lua")).write_text(policy, encoding="utf-8")
    drawing_manifest = json.loads((modifier / "replacement.json").read_text())
    drawing = (base / model["views"]["log-modifier-editor-drawing"]["script"]).read_text()
    drawing = drawing.replace('{"panel", "from", "data", "type", "submit"}',
                              '{"from", "data", "type", "submit", "panel"}')
    extra_label = '  if selectType == 5 then label(submitKey, 8, 122, 66) end'
    type_specific = drawing.replace("typeKey, submitKey)", "typeKey, submitKey, selectType)")
    type_specific = type_specific.replace("  host.editable_text()", extra_label + "\n  host.editable_text()")
    for name, composition in (
        ("panel-over-fields", drawing),
        ("type-specific-label", type_specific),
        ("editor-text-outside-panel", type_specific.replace('8, 122, 66', '270, 122, 66')),
        ("bad-editor-drawing", drawing.replace("  host.editable_text()", "  if not destination then host.editable_text() end")),
    ):
        drawing_manifest["views"]["drawing"] = {
            "script": name + ".lua", "replaces": "hacker-elite:log-modifier-editor-drawing",
        }
        write_json(modifier / (name + ".json"), drawing_manifest)
        (modifier / (name + ".lua")).write_text(composition, encoding="utf-8")
    command_manifest = json.loads((modifier / "replacement.json").read_text())
    commands = revised.replace("local function editor()",
                               'local function editor()\n    host.editor_command("type", "")\n'
                               '    host.editor_command("submit", "cycle-type")')
    for name, script in (
        ("remapped-editor", commands),
        ("bad-editor-command", commands.replace('"submit", "cycle-type"', '"submit", "unknown"')),
    ):
        command_manifest["views"]["window"]["script"] = name + ".lua"
        write_json(modifier / (name + ".json"), command_manifest)
        (modifier / (name + ".lua")).write_text(script, encoding="utf-8")
    editor_policy_manifest = json.loads((modifier / "replacement.json").read_text())
    for name, policy in (
        ("restricted-input", """
return {accept = function(action, field, type_id, running)
  assert(type_id == 5 and running)
  if action == "enter" or action == "text" then assert(field == "from" or field == "data") end
  return action == "enter"
end}
"""),
        ("rerouted-input", """
return {accept = function(action, field, type_id, running)
  assert(action == "submit" and type_id == 5 and running)
  return "cycle-type"
end}
"""),
        ("bad-input", "return {}"),
    ):
        editor_policy_manifest["views"]["input"] = {
            "script": name + ".lua", "replaces": "hacker-elite:log-modifier-editor-input",
        }
        write_json(modifier / (name + ".json"), editor_policy_manifest)
        (modifier / (name + ".lua")).write_text(policy, encoding="utf-8")
    visibility_manifest = json.loads((modifier / "replacement.json").read_text())
    for name, policy in (
        ("hidden-editor", '''local function visible(phase, has_draft)
    assert(phase == "editing" and has_draft)
    return false
end

return {visible = visible}
'''),
        ("bad-visibility", 'return {visible = function() return "open" end}'),
    ):
        visibility_manifest["views"]["editor-visibility"] = {
            "script": name + ".lua", "replaces": "hacker-elite:log-modifier-editor-visibility",
        }
        write_json(modifier / (name + ".json"), visibility_manifest)
        (modifier / (name + ".lua")).write_text(policy, encoding="utf-8")
    follow_manifest = json.loads((modifier / "replacement.json").read_text())
    for name, policy in (
        ("fixed-placement", """
return {follow = function(capability, selected, running, editing, moving)
  assert(capability == "log-modifier")
  return selected and running and not editing and not moving
end}
"""),
        ("bad-follow", 'return {follow = function() return "invalid" end}'),
    ):
        follow_manifest["views"]["follow"] = {
            "script": name + ".lua", "replaces": "hacker-elite:file-tool-follow",
        }
        write_json(modifier / (name + ".json"), follow_manifest)
        (modifier / (name + ".lua")).write_text(policy, encoding="utf-8")
    services_manifest = json.loads((modifier / "replacement.json").read_text())
    for name, slot, phase, preparation in (
        ("alternate-services", "ip-lookup", "ip-lookup", None),
        ("alternate-preparation", "file-tool", "file-tools", "voice-analysers"),
        ("invalid-frame-service", "file-tool", "cpu", None),
        ("invalid-input-service", "revelation-tracker", "file-tools", None),
        ("invalid-preparation-service", "file-tool", "file-tools", "notifications"),
    ):
        services_manifest["views"]["services"] = {
            "script": name + ".lua", "replaces": "hacker-elite:file-tool-services",
        }
        write_json(modifier / (name + ".json"), services_manifest)
        prepare = f'    host.prepare_input("{preparation}")\n' if preparation else ""
        (modifier / (name + ".lua")).write_text(f"""
local function compose(capability)
    assert(capability == "log-modifier")
{prepare}    host.services("{slot}", "{phase}")
    return "services"
end

return {{open = function() return "services" end, handle = function(state) return state end, compose = compose}}
""", encoding="utf-8")
    service_input = view_pack(root, model["version"], "modifier-service-input", "task-window-input")
    (service_input / "layout.lua").write_text("""
local function order(slot, kind, _modal, ...)
    local indices = {}
    for i = 1, select("#", ...) do
        local capability = select(i, ...)
        if slot ~= "ip-lookup" or kind ~= "text" or capability ~= "log-modifier" then
            indices[#indices + 1] = tostring(i)
        end
    end
    return table.concat(indices, " ")
end

return {order = order}
""", encoding="utf-8")
    shutil.copyfile(modifier / "replacement.json", modifier / "manifest.json")
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/log_modifier_layout.lua", root / "log_modifier_layout.lua")
    router = "task-window-routing"
    routes = (base / model["views"][router]["script"]).read_text()
    prefix = "local function handle(capability, phase, visible, following, running, device_kind)\n"
    keep_editor = '  if phase == "close" and capability == "log-modifier" then return capability end\n'
    folder = view_pack(root, model["version"], "logs-modifier-keep-editor", router,
                       modules=view_imports(base, model, router))
    (folder / "layout.lua").write_text(routes.replace(prefix, prefix + keep_editor))
    keep_work = '  if phase == "close" and capability == "password-breaker" then return capability end\n'
    folder = view_pack(root, model["version"], "password-keep-work", router,
                       modules=view_imports(base, model, router))
    (folder / "layout.lua").write_text(routes.replace(prefix, prefix + keep_work))
    shutil.copyfile(Path(__file__).parent / "lua/scenarios/log_modifier_close.lua", root / "log_modifier_close.lua")
    bad_modifier = view_pack(root, model["version"], "logs-modifier-bad-caption", target,
                             {"invalid": message("Invalid\ncaption")}, modules=modifier_modules)
    (bad_modifier / "layout.lua").write_text(
        source.replace('    editor()\nend', '''    host.caption("status.invalid", "logs-modifier-bad-caption:invalid", 0)
''' + caption_routes + '    editor()\nend'))
    manifest = json.loads((bad_modifier / "manifest.json").read_text())
    manifest["views"]["caption"] = {
        "script": "phase-caption.lua", "replaces": "hacker-elite:log-modifier-phase-caption",
    }
    write_json(bad_modifier / "manifest.json", manifest)
    (bad_modifier / "phase-caption.lua").write_text('''local function caption(previous, phase, recipe)
    if previous == "working" and phase == "finished" then return "status.invalid" end
    return recipe
end

return {caption = caption}
''', encoding="utf-8")
    bad_progress = view_pack(root, model["version"], "logs-modifier-bad-progress", "log-modifier-progress")
    (bad_progress / "layout.lua").write_text('''local function progress(_, phase, _, required)
    if phase == "finished" then return "invalid" end
    if required == 0 then return "reset" end
    return "update"
end

return {progress = progress}
''', encoding="utf-8")
    recovery=gameplay_pack(root/"logs-undeleter-custom")
    recovery["requires"].append("log-undeleter-v1")
    recovery["dependencies"]={"hacker-elite":model["version"]}
    rule=copy.deepcopy(model["behaviors"]["tasks.log-undeleter"]);rule["script"]="scripts/recovery.lua"
    recovery["behaviors"]={"recovery":rule};recovery["replacements"]={"hacker-elite:tasks.log-undeleter":"recovery"}
    write_json(root/"logs-undeleter-custom/manifest.json",recovery)
    (root/"logs-undeleter-custom/scripts/recovery.lua").write_text(behavior_script(base, "tasks.log-undeleter").read_text().replace("slot,60,0","slot,2,0"))
    entry_failure["dependencies"] = {"hacker-elite": model["version"]}
    write_json(root / "logs-entry-failure/manifest.json", entry_failure)
    feature = next(item for item in model["requires"] if item.startswith("world-authentication-"))
    declaration = copy.deepcopy(model["behaviors"]["world.authentication"])
    declaration["script"] = "scripts/flow.lua"
    for name in ("logs-denied", "connection-error"):
        manifest = gameplay_pack(root / name)
        manifest["requires"].append(feature)
        manifest["dependencies"] = {"hacker-elite": model["version"]}
        manifest["behaviors"] = {"authentication": declaration}
        manifest["replacements"] = {"hacker-elite:world.authentication": "authentication"}
        write_json(root / name / "manifest.json", manifest)
    source=behavior_script(base, "world.authentication").read_text()
    source=source.replace("        local threshold",'        if operation=="logs.read" then return false end\n        local threshold',1)
    (root / "logs-denied/scripts/flow.lua").write_text(source)
    shutil.copyfile(Path(__file__).parent / "fixtures/connection_error.lua", root / "connection-error/scripts/flow.lua")
    manifest, _ = translation_fixture(root / "connection-view-failure", namespace="hacker-elite", locale="en",
        messages={"desktop.gateway.connection.offline.title": message("\U0010ffff")},
        replaces=["desktop.gateway.connection.offline.title"])
    manifest["dependencies"]["hacker-elite"] = "0.1.0"
    write_json(root / "connection-view-failure/manifest.json", manifest)
    folder = root / "administration-custom"
    manifest=gameplay_pack(folder)
    manifest["dependencies"]={"hacker-elite":model["version"]}
    manifest["requires"].append("world-authentication-v10")
    declaration=copy.deepcopy(model["behaviors"]["world.authentication"]); declaration["script"]="scripts/flow.lua"
    manifest["behaviors"]={"authentication":declaration}
    manifest["replacements"]={"hacker-elite:world.authentication":"authentication"}
    write_json(folder / "manifest.json",manifest)
    source=behavior_script(base, "world.authentication").read_text().replace(
        'if host.cypher_known() and unlocked == 0 then host.grant("Admin", 1)',
        'if host.computer_role()=="uplink-internal" and host.cypher_difficulty()==300 and unlocked==17 then host.grant("Lua Admin",1)')
    (folder / "scripts/flow.lua").write_text(source)
    for suffix, target in (("main", "main-menu"), ("rejected", "bank-menu")):
        name = f"administration-return-{suffix}"
        pack = view_pack(root, model["version"], name, "remote-return")
        (pack / "layout.lua").write_text(f"""
local function handle(page, site, parent, ...)
    local allowed = {{}}
    for _, choice in ipairs({{...}}) do allowed[choice] = true end
    assert(page == "files" and site == "internal" and parent == "main-menu")
    assert(allowed["main-menu"] and allowed.administration and not allowed["bank-menu"])
    return "{target}"
end
return {{handle = handle}}
""", encoding="utf-8")
    for suffix, target in (("main", "main-menu"), ("rejected", "bank-menu")):
        name = f"administration-return-eligibility-{suffix}"
        pack = view_pack(root, model["version"], name, "remote-return-eligibility")
        (pack / "layout.lua").write_text(f"""
local function handle(page, site, parent, native_child, ...)
    local available = {{}}
    for _, choice in ipairs({{...}}) do available[choice] = true end
    assert(page == "files" and site == "internal" and parent == "main-menu" and not native_child)
    assert(available["main-menu"] and available.administration and not available["bank-menu"])
    return "{target}"
end
return {{handle = handle}}
""", encoding="utf-8")
    for suffix, role in (("main", ""), ("invalid", "unavailable")):
        name = f"administration-return-source-{suffix}"
        pack = view_pack(root, model["version"], name, "remote-return-source")
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(source, branch)
    assert(source == "files.list" and branch == "")
    host.command("view", "{role}")
    return source
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")
    for name,key in [("administration-cypher-failure","remote.internal.cypher.subtitle"),
                     ("administration-menu-failure","remote.internal.admin.logs.label"),
                     ("administration-logs-failure","remote.logs.header.action"),
                     ("administration-files-failure","remote.files.header.filename")]:
        manifest,_=translation_fixture(root / name, namespace="hacker-elite",locale="en",
            messages={key:message("private-admin-marker\ninvalid")},replaces=[key])
        manifest["dependencies"]={"hacker-elite":model["version"]}
        write_json(root / name / "manifest.json",manifest)
    site = "remote.test." if test_machine else "remote.internal."
    security = behavior_script(base, "world.security").read_text()
    start = security.index("local function variance(base)")
    end = security.index("local function running_system", start)
    practice = security[:start] + "local function variance(base) return 90 end\n\n" + security[end:]
    practice = practice.replace("false, 0, now\n", "false, 0, now + 90\n").replace("+ 1 + 0x80000000", "+ 2 + 0x80000000")
    folder = root / "password-trace-custom"
    manifest = gameplay_pack(folder)
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    manifest["requires"] += ["world-security-v10", "caught-immediate-v2"]
    manifest["behaviors"] = {}
    manifest["replacements"] = {}
    for target, name in (("world.security", "security"), ("world.caught-immediate", "caught-immediate")):
        declaration = copy.deepcopy(model["behaviors"][target])
        declaration["script"] = "scripts/flow.lua"
        manifest["behaviors"][name] = declaration
        manifest["replacements"][f"hacker-elite:{target}"] = name
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text(practice)
    for name, messages in [
        ("translated", {"remote.internal.userid.known-code": {
            "format": "icu-mf1", "text": "Display 'only': {code}", "arguments": {"code": "string"}}}),
        ("menu-failure", {site + "menu.subtitle": message("Too many lines\n" * 20)}),
        ("welcome-failure", {"remote.test.welcome.subtitle": message("Too many lines\n" * 20)}),
        ("password-trace-view-failure", {"desktop.gateway.disconnected.remote.body": message("")}),
        ("tracker-caption-failure", {"trace-tracker.ui.status.percentage": {
            "format": "icu-mf1", "text": "{percentage,number,::precision-integer group-off}\ninvalid",
            "arguments": {"percentage": "integer"}}}),
        ("tracker-update-failure", {"trace-tracker.ui.status.percentage": {
            "format": "icu-mf1", "text": "{percentage,plural, =50{invalid\ncaption} other{Trace: # %}}",
            "arguments": {"percentage": "integer"}}}),
    ]:
        manifest, _ = translation_fixture(root / name, namespace="hacker-elite", locale="en",
                                           messages=messages, replaces=list(messages))
        manifest["dependencies"]["hacker-elite"] = "0.1.0"
        if any(value.get("format", "plain") == "icu-mf1" for value in messages.values()):
            manifest["requires"].append("messageformat-v1")
        write_json(root / name / "manifest.json", manifest)
    folder = root / "permission-error"
    manifest = gameplay_pack(folder)
    manifest["requires"].append("world-authentication-v10")
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    behavior = copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.authentication"])
    behavior["script"] = "scripts/flow.lua"
    manifest["behaviors"] = {"authentication": behavior}
    manifest["replacements"] = {"hacker-elite:world.authentication": "authentication"}
    write_json(folder / "manifest.json", manifest)
    (folder / "scripts/flow.lua").write_text('return {password=function(c) host.deny();return nil end,cypher=function(u) host.deny();return nil end,connection=function() return "allowed" end, authenticate=function(a,n,c,r,k) if (a=="128.185.0.8" and n==r and c==k) or (a=="128.185.0.4" and n=="admin" and c=="rosebud") then host.grant(n,5) else host.deny() end; return nil end, permits=function() error("permission preflight failed") end, credential=function() host.deny(); return nil end}')

    messages={"password-breaker.ui.title":message("Décrypteur des mots de passe"),
              "password-breaker.ui.task.title":message("Décrypteur"),
              "password-breaker.ui.waiting":message("Choisissez la cible du code")}
    manifest,_=translation_fixture(root / "password-translated",namespace="hacker-elite",locale="en",
                                   messages=messages,replaces=list(messages))
    manifest["dependencies"]["hacker-elite"]="0.1.0"
    write_json(root / "password-translated/manifest.json",manifest)
    for name, code in [("password-unicode", "e\u0301"), ("password-long", "z" * 63)]:
        folder=root / name
        manifest=gameplay_pack(folder)
        declaration=copy.deepcopy(json.loads((base / "manifest.json").read_text())["behaviors"]["world.authentication"])
        declaration["script"]="scripts/flow.lua"
        manifest["requires"].append("world-authentication-v10")
        manifest["dependencies"]={"hacker-elite":"0.1.0"}
        manifest["behaviors"]={"accounts":declaration}
        manifest["replacements"]={"hacker-elite:world.authentication":"accounts"}
        write_json(folder / "manifest.json",manifest)
        example=Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs/org.example.authentication/scripts/authentication.lua"
        source=example.read_text().replace('return "practice", 7, 30', 'return "'+code+'", 7, 30')
        (folder / "scripts/flow.lua").write_text(source)


def benchmark_navigation(root, runner, data, base, examples):
    tests = Path(__file__).resolve().parent
    editable = shutil.copytree(base, root / "editable")
    manifest = json.loads((editable / "manifest.json").read_text(encoding="utf-8"))
    script = editable / manifest["views"]["remote-menu-child"]["script"]
    bundled = script.read_text(encoding="utf-8")
    signature = "local function handle(site, admin, operation, ...)\n"
    assert bundled.count(signature) == 1
    edit = '  if site == "test" and operation == "console.open" then return "files.list" end\n'
    edited = bundled.replace(signature, signature + edit)
    command = [runner, root, data, editable, tests / "fixtures/calendar-fallback.ttf", examples,
               tests / "lua/scenarios/remote_navigation_edit.lua"]
    binary = hashlib.sha256(runner.read_bytes()).hexdigest()
    home = root / "remote-navigation-profiles"

    def saved():
        return {p.relative_to(home): (p.stat().st_mtime_ns, p.read_bytes())
                for p in home.rglob("*") if p.is_file()}

    subprocess.run(command, cwd=root, check=True, timeout=60)
    checkpoint = saved()
    assert checkpoint, "Missing navigation checkpoint"
    trials = {"console": [], "files": []}
    fingerprints = set()
    for trial in range(6):
        workloads = [("console", bundled), ("files", edited)]
        if trial % 2:
            workloads.reverse()
        for expected, source in workloads:
            started = time.time_ns()
            script.write_text(source, encoding="utf-8")
            result = subprocess.run([*command, "--resume", "remote-navigation"], cwd=root,
                                    capture_output=True, encoding="utf-8", timeout=60)
            if result.returncode:
                raise RuntimeError(result.stderr)
            marker, = (line.split() for line in result.stdout.splitlines() if line.startswith("Presented "))
            _, outcome, presented, fingerprint = marker
            assert outcome == expected, f"Expected {expected}, presented {outcome}"
            assert int(presented) > started, "Invalid presentation timestamp"
            assert saved() == checkpoint, "Navigation replay wrote the saved checkpoint"
            fingerprints.add(fingerprint)
            seconds = (int(presented) - started) / 1e9
            print(f"{outcome} trial {trial}: {seconds:.3f}s to frame", flush=True)
            if trial:
                trials[outcome].append(seconds)
    assert len(fingerprints) == 1, "Navigation edit changed gameplay identity"
    assert hashlib.sha256(runner.read_bytes()).hexdigest() == binary, "Desktop scenario binary changed"
    for label, samples in trials.items():
        print(f"{label}: {', '.join(f'{sample:.3f}' for sample in samples)} (median {median(samples):.3f}s)")


if __name__ == "__main__":
    contract, data, base = (Path(value).resolve() for value in sys.argv[1:4])
    test_machine = "--test-machine" in sys.argv
    examples = Path(sys.argv[sys.argv.index("--rule-packs") + 1]).resolve() if "--rule-packs" in sys.argv else Path(__file__).resolve().parent.parent / "tests/fixtures/rule-packs"
    retail = []
    if "--retail" in sys.argv:
        i = sys.argv.index("--retail")
        retail = [sys.argv[i+1], str(Path(sys.argv[i+2]).resolve(strict=True))]
    with tempfile.TemporaryDirectory(prefix="hacker élite Internal Services ") as directory:
        root = Path(directory)
        variants(root, base, test_machine)
        if not retail:
            fixtures(root, base)
            (root / "graphics/software").mkdir(exist_ok=True)
            for family in ("audioon", "audiooff"):
                for index, suffix in enumerate(("", "_h", "_c")):
                    color = [40 + index * 30, 70, 90] if family == "audioon" else [50, 80 + index * 30, 100]
                    (root / f"graphics/software/{family}{suffix}.tif").write_bytes(
                        tiff(20, 13, 3, bytes(color) * 20 * 13))
            (root / "graphics/software/go.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
            (root / "graphics/software/cpy.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
            (root / "graphics/software/dec.tif").write_bytes(tiff(20,15,3,bytes([20,120,200])*20*15))
            (root / "graphics/software/log.tif").write_bytes(tiff(20,15,3,bytes([80,160,30])*20*15))
            (root / "graphics/software/log-alternate.tif").write_bytes(tiff(20, 15, 3, bytes((98, 103, 181)) * 20 * 15))
            for name, width, height in [("userid",220,120),("proceed",80,15),("proceed_h",80,15),("proceed_c",80,15)]:
                (root / f"graphics/{name}.tif").write_bytes(tiff(width,height,3,bytes([30,60,90])*width*height))
        scenario = next((sys.argv[sys.argv.index(flag) + 1] for flag in ("--scenario", "--case") if flag in sys.argv), None)
        administration = "--administration" in sys.argv or (scenario and scenario.startswith("administration"))
        native_case = scenario and scenario.startswith(("rankings", "logs", "password", "tracker-"))
        if not native_case:
            tests = Path(__file__).resolve().parent
            runner = (Path(sys.argv[sys.argv.index("--runner") + 1]).resolve() if "--runner" in sys.argv
                      else contract.with_name("desktop-scenario" + contract.suffix))
            suite = "test_machine.lua" if test_machine else "internal_services.lua"
            if administration:
                suite = "administration.lua"
            if "--benchmark-navigation" in sys.argv:
                assert test_machine and not retail, "Use --test-machine with the synthetic navigation fixture"
                benchmark_navigation(root, runner, data, base, examples)
                sys.exit(0)
            result = subprocess.run([runner, root, data, base, tests / "fixtures/calendar-fallback.ttf", examples,
                                     tests / "lua/scenarios" / suite, *retail,
                                     *(["--case", scenario] if scenario else [])],
                                    cwd=root, capture_output=True, encoding="utf-8", timeout=150, check=False)
            assert all(marker not in result.stdout + result.stderr
                       for marker in ("scenario-private-key", "native-admin", "private-admin-marker"))
            print(result.stdout, end="")
            if result.returncode:
                raise RuntimeError(result.stderr)
            if "--capture" in sys.argv:
                output = Path(sys.argv[sys.argv.index("--capture") + 1])
                output.mkdir(parents=True, exist_ok=True)
                for pattern in ("uplink-*.bmp", "connection-*.bmp"):
                    for frame in root.glob(pattern):
                        shutil.copy2(frame, output)
            if scenario or administration:
                sys.exit(0)
        result = subprocess.run([str(contract), directory, str(data), str(base),
                                 str(Path(__file__).parent.resolve() / "fixtures/calendar-fallback.ttf"), str(examples), *retail,
                                 *(["--scenario", scenario] if scenario else []),
                                 *(["--trace-logging"] if "--trace-logging" in sys.argv else []),
                                 *(["--test-machine"] if test_machine else [])],
                                cwd=directory, capture_output=True, encoding="utf-8",
                                timeout=240 if test_machine and not scenario else 150, check=False)
        assert all(marker not in result.stdout + result.stderr for marker in ("userid-private-key", "private-task-notice-marker"))
        assert all(marker not in result.stderr for marker in ["log-owner-private-marker","log-data3-private-marker","private-heading-marker","private-deletion-caption-marker","private-recovery-caption-marker","private-admin-marker","Event 18"] )
        print(result.stdout, end="")
        if "--capture" in sys.argv:
            for name in ("access-logs.bmp", "log-deleter.bmp", "log-undeleter.bmp", "password-breaker.bmp", "trace-tracker.bmp"):
                if (root / name).exists():
                    shutil.copy2(root / name, sys.argv[sys.argv.index("--capture")+1])
        if result.returncode:
            raise RuntimeError(f"Internal Services exited {result.returncode}: {result.stderr}")
        if "--trace-logging" in sys.argv:
            records = [line.partition("] ")[2] for line in result.stderr.splitlines() if line.startswith("[tracing ")]
            assert any("Active trace started" in line for line in records), records
            if scenario == "password-trace-view-failure":
                failed = [line for line in records if "World security update rejected" in line]
                assert len(failed) == 1 and "stage=disconnect-presentation" in failed[0], records
                assert not any("Active trace caught" in line or "Active trace advanced" in line for line in records), records
            elif scenario in ("tracker-caught-hidden", "tracker-caught-closed"):
                caught = [line for line in records if "Active trace caught" in line]
                assert len(caught) == 1 and "progress=4/4" in caught[0], records
                hops = [line for line in records if "Active trace advanced" in line]
                assert len(hops) == 4 and "reached=127.0.0.1" in hops[-1], records
            elif scenario.startswith(("logs-deleter","logs-undeleter")):
                event="Log recovery" if scenario.startswith("logs-undeleter") else "Log deletion"
                assert not any("Active trace caught" in line for line in records),records
                if scenario.endswith("-proxy"):
                    assert any("Log targeting rejected" in line and "reason=proxy" in line for line in records),records
                    assert not any((event+" target") in line or (event+" edit committed") in line for line in records),records
                elif scenario.endswith("-bad-caption"):
                    if scenario.startswith("logs-deleter"):
                        shown, = [line.split("=", 1)[1] for line in result.stdout.splitlines()
                                  if line.startswith("Log Deleter dialog reference=")]
                        failure, = [line for line in records if line.startswith(f"error: ref={shown} ")]
                        assert "Desktop task update -> task " in failure and "Log Deleter presentation-preflight" in failure
                    else:
                        assert any((event+" failed") in line for line in records),records
                    assert not any((event+" edit committed") in line for line in records),records
                else:
                    assert any((event+" target") in line and "slot=18" in line and "outcome=admitted" in line for line in records),records
                    assert any((event+" edit committed") in line for line in records),records
                    assert sum((event+" finished") in line for line in records)==1,records
            elif scenario.startswith("logs"):
                targets=[line for line in records if "Log targeting ignored" in line]
                assert len(targets)==(1 if scenario in ("logs","logs-fallback") else 0), records
                assert all("reason=no-selected-tool" in line and "slot=18" in line for line in targets), records
                assert not any("Active trace caught" in line or "Active trace advanced" in line for line in records), records
            else:
                raise AssertionError("No trace-log assertions selected for " + scenario)
            print("Desktop trace publication diagnostics passed")
