# SPDX-License-Identifier: GPL-3.0-or-later

import copy
import json
import struct
import subprocess
import sys
import tempfile
from login_fixture import assert_returning_agent_preferences, returning_agent_command
from pathlib import Path

from catalog_fixture import message, write_json
from effect_voices import wav
from gameplay_pack_fixture import gameplay_pack
from gateway_fixture import write_gateway_catalog
from gateway_layout_fixture import layout_images
from links import scroll_images
from session_startup import fixtures as startup_fixtures
from tiff_probe import tiff
from view_fixture import reload_fixture, view_pack


def behavior_pack(root, target, feature, exports, source):
    manifest = gameplay_pack(root)
    manifest["id"] = "org.example.desktop"
    manifest["requires"].append(feature)
    manifest["dependencies"] = {"hacker-elite": "0.1.0"}
    manifest["behaviors"] = {
        "flow": {
            "script": "scripts/flow.lua",
            "state_schema": None,
            "exports": {
                name: {"function": name, "arguments": args, "result": "nil"}
                for name, args in exports.items()
            },
        }
    }
    manifest["replacements"] = {target: "flow"}
    write_json(root / "manifest.json", manifest)
    (root / "scripts/flow.lua").write_text(source, encoding="utf-8")
    write_json(
        root / "locales/en.json",
        {
            "format_version": 1,
            "locale": "en",
            "messages": {
                "title": message("Autre page"),
                "body": message("Choisissez encore"),
                "blank": message(" "),
                "ready": message("Écran du Gateway"),
                "ok": message("OK"),
                "tip": message("Continuer"),
            },
        },
    )
    return manifest


def connection_analysis_assets(root):
    analyser = root / "graphics/analyser"
    analyser.mkdir(exist_ok=True)
    for name, size, blue in [
        ("localhost", 40, 150), ("remotehost", 40, 180), ("unknown", 32, 110),
        ("secure", 32, 230), ("nonsecure", 32, 75),
    ]:
        pixels = bytearray(bytes((30, 60, blue)) * size * size)
        if size == 32:
            # The fixture theme uses RGB (0.1, 0.2, 0.3) as its background key.
            key = bytes((26, 51, 77))
            for y in range(size):
                for x in range(size):
                    if x < 2 or y < 2 or x >= size - 2 or y >= size - 2 or (x, y) == (6, 6):
                        offset = (y * size + x) * 3
                        pixels[offset:offset + 3] = key
        suffixes = ("",) if name == "unknown" else ("", "_h", "_c")
        for suffix in suffixes:
            (analyser / f"{name}{suffix}.tif").write_bytes(tiff(size, size, 3, bytes(pixels)))


def fixtures(root, base):
    startup_fixtures(root, base)
    write_gateway_catalog(root)
    layout_images(root)
    scroll_images(root)
    (root / "sounds").mkdir(exist_ok=True)
    for sound in ("close", "addlink", "softwaremenu", "runsoftware", *(str(digit) for digit in range(1, 10))):
        (root / f"sounds/{sound}.wav").write_bytes(
            wav(struct.pack("<h", 16384) * 22050, bits=16)
        )
    for name in ["worldmaplarge", "worldmaplarge_defcon"]:
        (root / f"graphics/{name}.tif").write_bytes(
            tiff(8, 8, 3, bytes([20, 40, 60]) * 64)
        )
    from navigation_fixture import translations, retired_packs
    translations(root, base, "desktop-", [
        ("custom", {"desktop.gateway.started": "Écran du Gateway e\u0301"}),
        ("bad-setup", {"desktop.gateway.setup.body": "\U0010ffff"}),
        ("bad-tip", {"desktop.gateway.tutorial.tooltip": "\U0010ffff"}),
        ("bad-start", {"desktop.gateway.started": "\U0010ffff"}),
    ])
    retired_packs(root, base)
    manifest = behavior_pack(
        root / "desktop-clock-failure",
        "hacker-elite:session.clock",
        "session-clock-v2",
        {"advance": ["integer"] * 4},
        'return {advance=function(speed) if speed == 2 then error("clock stopped") end; return nil end}',
    )
    manifest["behaviors"]["flow"]["exports"]["advance"]["result"] = "nil"
    manifest["id"] = "org.example.clock"
    write_json(root / "desktop-clock-failure/manifest.json", manifest)
    manifest = behavior_pack(
        root / "desktop-clock-count",
        "hacker-elite:session.clock",
        "session-clock-v2",
        {"advance": ["integer"] * 4},
        "return {advance=function() host.step(1,false,false); return nil end}",
    )
    manifest["id"] = "org.example.clock"
    manifest["behaviors"]["flow"]["exports"]["advance"]["result"] = "nil"
    write_json(root / "desktop-clock-count/manifest.json", manifest)
    pack = view_pack(root, "0.1.0", "desktop-clock-selection", "frontend-update")
    (pack / "layout.lua").write_text("""
return {update = function(screen, operation)
    if operation == "gateway.select" then
        return "startup session-clock screen music autosave preferences"
    elseif screen == "desktop" then
        return "startup opening-clock screen music autosave preferences"
    end
    return "startup opening-clock session-clock screen music autosave preferences"
end}
""", encoding="utf-8")


def local_form_fixture(root):
    from view_fixture import view_pack

    pack = view_pack(root, "0.1.0", "local-form", "desktop-pane-form", {
        "summary": message("Local summary"),
        "details": message("Local details"),
        "show": message("Show details"),
        "invalid": message("Invalid action"),
        "close": message("Close"),
    })
    (pack / "layout.lua").write_text("""
local function empty() return "" end
local function handle(pane)
    if pane == "hacker-elite:hardware-pane" then return "local-form:details" end
    if pane == "hacker-elite:mail-composer" then return pane end
    if pane == "pane-action-rules:report" or pane == "pane-action-rules:history" then return pane end
    error("Unexpected pane")
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
    source = """
local prefix = "local-form:"
local function compose(state, address)
    assert(address == "")
    host.text("local_title", prefix .. state, "title", LEFT, 180, 180, 25, "", "")
    host.text("local_details", prefix .. "show", "button", LEFT, 210, 180, 24, "details", "")
    host.text("local_invalid", prefix .. "invalid", "button", LEFT, 240, 180, 24, "invalid", "")
    host.text("local_close", prefix .. "close", "button", LEFT, 270, 180, 24, "close", "")
    if state == "details" then
        host.text("local_back", prefix .. "summary", "button", 740, 80, 180, 24, "summary", "")
    end
    return "form"
end
local function handle(state, action)
    if action == "details" or action == "summary" then return action end
    if action == "invalid" then
        host.command("close", "unexpected")
        return state
    end
    if action == "close" then host.command("close", "") end
    return state
end
return {open = function() return "summary" end, compose = compose, handle = handle}
"""
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["requires"].append("desktop-forms-v1")
    manifest["views"]["details"] = {"script": "details.lua", "desktop_form": True}
    (pack / "details.lua").write_text(source.replace("LEFT", "700"), encoding="utf-8")
    write_json(manifest_path, manifest)
    manifest["views"]["details"]["script"] = "edited.lua"
    (pack / "edited.lua").write_text(source.replace("LEFT", "720"), encoding="utf-8")
    write_json(pack / "edited.json", manifest)
    del manifest["views"]["details"]["desktop_form"]
    write_json(pack / "unregistered.json", manifest)


def local_action_fixture(root):
    from view_fixture import view_pack

    pack = view_pack(root, "0.1.0", "pane-action-rules", "desktop-pane-form", {
        "request": message("Request report"),
        "unknown": message("Unknown action"),
        "rollback": message("Reject report"),
        "foreign": message("Foreign action"),
        "notice.from": message("Reports desk"),
        "notice.subject": message("Requested report"),
        "notice.body": message("The requested report is ready."),
    })
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["requires"] += ["behaviors-v1", "pack-session-actions-v1", "pack-event-notice-v1"]
    manifest["dependencies"]["local-form"] = "1.0.0"
    manifest["views"]["window"]["replaces"] = "local-form:details"
    manifest["replacements"] = {}
    manifest["behaviors"] = {
        f"actions.{name}": {
            "script": "src/game/actions.lua",
            "state_schema": None,
            "exports": {"run": {"function": name, "arguments": ["integer"], "result": "nil"}},
        }
        for name in ("request", "rollback")
    }
    manifest["behaviors"]["events.report"] = {
        "script": "src/game/report.lua",
        "state_schema": None,
        "exports": {
            "accepts": {"function": "accepts", "arguments": ["string"], "result": "boolean"},
            "dispatch": {"function": "dispatch", "arguments": ["string", "integer", "integer"], "result": "nil"},
        },
    }
    write_json(manifest_path, manifest)

    (pack / "layout.lua").write_text("""
local function compose()
    for index, action in ipairs({"request", "unknown", "rollback", "foreign"}) do
        host.text("report_" .. action, "pane-action-rules:" .. action, "button",
            720, 180 + 26 * index, 180, 24, action, "")
    end
    return "form"
end
local function handle(state, action)
    if action == "foreign" then action = "local-form:request" end
    host.command("pack.action", action)
    return state
end
return {open = function() return "report" end, compose = compose, handle = handle}
""", encoding="utf-8")
    (pack / "src/game").mkdir(parents=True)
    (pack / "src/game/actions.lua").write_text("""
local function request(now)
    host.schedule("report", "", now + 1)
    return nil
end
local function rollback(now)
    request(now)
    error("Report rejected after scheduling")
end
return {request = request, rollback = rollback}
""", encoding="utf-8")
    (pack / "src/game/report.lua").write_text("""
local function dispatch(_, deadline, now)
    assert(now > deadline)
    local prefix = "pane-action-rules:notice."
    host.deliver_notice(prefix .. "from", prefix .. "subject", prefix .. "body")
    return nil
end
return {accepts = function(payload) return payload == "" end, dispatch = dispatch}
""", encoding="utf-8")


def local_toolbar_fixtures(root):
    pack = root / "pane-action-rules"
    manifest = json.loads((pack / "manifest.json").read_text())
    manifest["requires"].append("desktop-forms-v1")
    manifest["views"]["report"] = {"script": "report.lua", "desktop_form": True}
    (pack / "report.lua").write_bytes((pack / "layout.lua").read_bytes())
    manifest["views"]["history"] = {"script": "history.lua", "desktop_form": True}
    (pack / "history.lua").write_text("""
local function compose()
    host.text("report_history", "pane-action-rules:notice.subject", "button", 720, 180, 180, 25, "close", "")
    return "form"
end
local function handle(state, action)
    if action == "close" then host.command("close", "") end
    return state
end
return {open = function() return "history" end, compose = compose, handle = handle}
""", encoding="utf-8")
    source = """
local report, history = "pane-action-rules:report", "pane-action-rules:history"

local function icon(id, image, x, y, action)
    host.image(id, "hud/" .. image .. ".tif", "hud/" .. image .. "_h.tif",
        "hud/" .. image .. "_c.tif", x, y, 24, 24, 85, action, "")
    host.toggle_when(action)
end

local function compose(_, height, part)
    local y = height - 42
    if part == "lan-view" then
        host.text("hud_lanview", "hacker-elite:public-service.lan-router.view.toggle", "button",
            222, y, 32, 24, "lan-view", "")
    elseif part == "connection-analysis" then
        icon("hud_analyser", "analyser", 195, y, "hacker-elite:connection-analysis")
    else
        icon("hud_sendmail", "newmail", 168, y, "hacker-elite:mail-composer")
        for i, item in ipairs(panes) do
            local action = item == "report" and report or history
            icon("hud_pack_" .. item, "pack-toolbar", offset + 27 * i, y, action)
        end
    end
    return "form"
end

local function handle(state, action, analysis, selected, lan)
    if action == "lan-view" and lan then
        host.command("toggle-lan", "")
    elseif action == "hacker-elite:mail-composer" or action == report or action == history or
           (action == "hacker-elite:connection-analysis" and analysis) then
        host.command("navigate", action == selected and "none" or action)
    end
    return state
end

return {open = function() return "toolbar" end, compose = compose, handle = handle}
"""
    for name, configuration in (
        ("toolbar", 'local panes, offset = {"report", "history"}, 260'),
        ("toolbar-omitted", 'local panes, offset = {"history"}, 260'),
        ("toolbar-edited", 'local panes, offset = {"history", "report"}, 275'),
    ):
        script = f"{name}.lua"
        (pack / script).write_text(configuration + "\n" + source, encoding="utf-8")
        manifest["views"]["toolbar"] = {"script": script, "replaces": "hacker-elite:hud-toolbar"}
        write_json(pack / f"{name}.json", manifest)

    for suffix, rgb in (("", (220, 0, 0)), ("_h", (0, 0, 220)), ("_c", (0, 220, 0))):
        target = root / f"graphics/hud/pack-toolbar{suffix}.tif"
        target.write_bytes(tiff(24, 24, 3, bytes(rgb) * (24 * 24)))


def local_refresh_fixture(root):
    pack = root / "pane-action-rules"
    manifest = json.loads((pack / "toolbar.json").read_text())
    caption = """
local function compose()
    host.text("timed_caption", "pane-action-rules:notice.subject", "clipped-title",
        720, 180, 180, 25, "", "")
    host.reveal_steps(25)
    return "form"
end
return {open = function() return "caption" end, compose = compose, handle = function(state) return state end}
"""
    for name in ("report", "history"):
        script = f"{name}-timed-caption.lua"
        manifest["views"][name]["script"] = script
        (pack / script).write_text(caption, encoding="utf-8")
    manifest["views"]["update"] = {"script": "update.lua", "replaces": "hacker-elite:desktop-update"}
    (pack / "update.lua").write_text("""
local function update()
    local operation = host.local_form_operation()
    local snapshot = host.local_form_snapshot()
    if operation == "pane-action-rules:report" or operation == "pane-action-rules:history" then
        assert(snapshot == "")
        if operation == "pane-action-rules:report" then host.update_local_form() end
    elseif operation == "hacker-elite:mail-composer" then
        assert(snapshot == "mail-draft")
        host.update_local_form()
    end
    return "updated"
end
return {update = update}
""", encoding="utf-8")
    write_json(pack / "manifest.json", manifest)
    del manifest["views"]["update"]
    manifest["views"]["refresh"] = {
        "script": "refresh.lua", "replaces": "hacker-elite:desktop-local-form-refresh",
    }
    (pack / "refresh.lua").write_text("""
return {phase = function(kind, operation, snapshot)
    if operation == "pane-action-rules:history" then
        assert(kind == "registered" and snapshot == "")
        return ""
    elseif operation == "pane-action-rules:report" then
        assert(kind == "registered" and snapshot == "")
        return "before-layout"
    elseif operation == "hacker-elite:mail-composer" then
        assert(kind == "composer" and snapshot == "mail-draft")
        return "after-layout"
    end
    return "after-remote"
end}
""", encoding="utf-8")
    write_json(pack / "refresh-policy.json", manifest)


def gateway_dialog_fixtures(root, base):
    from view_fixture import view_pack

    version = json.loads((base / "manifest.json").read_text(encoding="utf-8"))["version"]
    for name, destination in (
        ("dialog-redirect", "gateway.restore"),
        ("dialog-missing", "gateway.unregistered"),
        ("dialog-unavailable", "records.read"),
    ):
        pack = view_pack(root, version, name, "gateway-dialog-destination")
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(source, requested, connected)
    assert(source == "gateway.boot" and requested == "gateway.setup" and not connected)
    host.command("form", "{destination}")
    return source
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")


    for name, target in (
        ("gateway-policy-retry", "gateway-policy-retry:destination"),
        ("gateway-policy-foreign", "gateway-policy-unrelated:window"),
        ("gateway-policy-forbidden-task", "hacker-elite:gateway-tutorial-destination"),
    ):
        pack = view_pack(root, version, name, "gateway-destination-policy")
        (pack / "layout.lua").write_text(f"""
local function select_policy(request, source, requested, connected)
    assert(request == "open" and requested == "gateway.links" and not connected)
    if source == "gateway.setup" then return "hacker-elite:gateway-open-destination" end
    assert(source == "gateway.restore")
    return "{target}"
end
return {{select = select_policy}}
""", encoding="utf-8")
        if name == "gateway-policy-retry":
            path = pack / "manifest.json"
            manifest = json.loads(path.read_text())
            manifest["views"]["destination"] = {"script": "destination.lua"}
            write_json(path, manifest)
            (pack / "destination.lua").write_text("""
local function empty() return "" end
return {open = empty, compose = empty, handle = function(source, requested, connected)
    assert(source == "gateway.restore" and requested == "gateway.links" and not connected)
    host.command("form", "gateway.setup")
    return source
end}
""", encoding="utf-8")

    unrelated = view_pack(root, version, "gateway-policy-unrelated", "gateway-open-destination")
    path = unrelated / "manifest.json"
    manifest = json.loads(path.read_text())
    del manifest["views"]["window"]["replaces"]
    write_json(path, manifest)
    (unrelated / "layout.lua").write_text("""
local function empty() return "" end
return {open = empty, compose = empty, handle = function(source)
    host.command("saved-links", "")
    return source
end}
""", encoding="utf-8")


def gateway_open_fixtures(root, base):
    from view_fixture import view_pack

    version = json.loads((base / "manifest.json").read_text(encoding="utf-8"))["version"]
    for name, action in (
        ("open-redirect", 'host.command("form", "gateway.setup")'),
        ("open-public-server", 'assert(connected); host.command("public-server", "public-server.menu")'),
        ("open-unavailable", 'host.command("public-server", "public-server.menu")'),
        ("open-unregistered", 'host.command("form", "gateway.unregistered")'),
    ):
        pack = view_pack(root, version, name, "gateway-open-destination")
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(source, requested, connected)
    assert(requested == "gateway.links")
    if source == "gateway.setup" then
        host.command("saved-links", "")
    else
        assert(source == "gateway.restore")
        {action}
    end
    return source
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")


def gateway_tutorial_fixtures(root, base):
    from view_fixture import view_pack

    version = json.loads((base / "manifest.json").read_text(encoding="utf-8"))["version"]
    for name, action in (
        ("tutorial-skip", 'host.command("saved-links", "")'),
        ("tutorial-rejected", 'host.command("form", "gateway.unregistered")'),
    ):
        pack = view_pack(root, version, name, "gateway-tutorial-destination")
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(source, requested, connected)
    assert(source == "gateway.setup" and requested == "gateway.links" and not connected)
    {action}
    return source
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")

    pack = view_pack(root, version, "tutorial-task-rejected", "task-window-presenter")
    (pack / "layout.lua").write_text("""
return {select = function(_, phase, _, kind)
    if phase == "launch" and kind == "tutorial" then return "invalid" end
    return kind
end}
""", encoding="utf-8")


def gateway_links_map_fixtures(root, base):
    from view_fixture import view_pack

    version = json.loads((base / "manifest.json").read_text(encoding="utf-8"))["version"]
    for name, policy, choice in (
        ("links-map-keep", "gateway-notice-map-handoff", "keep"),
        ("tutorial-map-keep", "gateway-tutorial-map-handoff", "keep"),
        ("tutorial-map-invalid", "gateway-tutorial-map-handoff", "unknown"),
    ):
        pack = view_pack(root, version, name, policy)
        (pack / "layout.lua").write_text(f"""
local function empty() return "" end
local function handle(source)
    assert(source == "gateway.setup")
    return "{choice}"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")


    for name, tutorial, choice in (
        ("links-selected-map-keep", False, "keep"),
        ("tutorial-selected-map-keep", True, "keep"),
        ("tutorial-selected-map-invalid", True, "unknown"),
    ):
        pack = view_pack(root, version, name, "gateway-links-map-policy")
        path = pack / "manifest.json"
        manifest = json.loads(path.read_text())
        manifest["views"]["handoff"] = {"script": "handoff.lua"}
        write_json(path, manifest)
        (pack / "layout.lua").write_text(f"""
return {{select = function(source, launch_tutorial)
    assert(source == "gateway.setup" and launch_tutorial == {json.dumps(tutorial)})
    return "{name}:handoff"
end}}
""", encoding="utf-8")
        (pack / "handoff.lua").write_text(f"""
local function empty() return "" end
local function handle(source)
    assert(source == "gateway.setup")
    return "{choice}"
end
return {{open = empty, compose = empty, handle = handle}}
""", encoding="utf-8")


def request_order_fixtures(root, base):
    from view_fixture import view_imports, view_pack

    retention = view_pack(root, "0.1.0", "pane-retention", "desktop-pane-retention")
    source = Path(__file__).parent / "fixtures/desktop-pane-retention.lua"
    (retention / "layout.lua").write_bytes(source.read_bytes())

    for name, order in (
        ("shell-notifications-first", "logoff notifications lan-view connection-analysis toolbar compact-map expanded-map"),
        ("shell-invalid-order", "logoff notifications lan-view connection-analysis toolbar compact-map"),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-shell-requests")
        (pack / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")

    model = json.loads((base / "manifest.json").read_text())
    target = "hud-notifications"
    pack = view_pack(root, model["version"], "notification-actions", target,
                     modules=view_imports(base, model, target))
    source = (base / model["views"][target]["script"]).read_text(encoding="utf-8")
    start = source.index("local function handle(")
    (pack / "layout.lua").write_text(source[:start] + """local function handle(state, action, selected)
  if action == "mission" then
    host.command("open", "hacker-elite:status-pane")
  elseif selected then
    host.command("close", "hacker-elite:status-pane")
  else
    host.command("open", "")
  end
  return state
end

return { open = function() return "notifications" end, compose = compose, handle = handle }
""", encoding="utf-8")

    pack = view_pack(root, "0.1.0", "pane-phase", "desktop-pane-phase")
    (pack / "layout.lua").write_text("""local function empty() return "" end
local function handle(operation, snapshot)
    if operation == "pane.mail" then
        assert(snapshot == "")
        return "shell"
    end
    if operation == "hacker-elite:hardware-pane" then
        assert(snapshot == "gateway-hardware")
        return "invalid"
    end
    return "after-layout"
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")

    first = "remote view-errors local-after-layout shell bank-menu bank-account"
    rest = "local-before-layout gateway-layout links public-form raise-overlays"
    for name, order in (
        ("requests-local-first", f"{first} {rest}"),
        ("requests-invalid-order", f"{first} {rest} shell"),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-requests")
        (pack / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")

    pack = view_pack(root, "0.1.0", "requests-development", "desktop-requests")
    scripts = base / "src/app/desktop"
    (pack / "layout.lua").write_bytes((scripts / "requests.lua").read_bytes())
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    for name in ("shell", "remote"):
        script = f"{name}_requests.lua"
        (pack / script).write_bytes((scripts / script).read_bytes())
        manifest["views"][name] = {"script": script, "replaces": f"hacker-elite:desktop-{name}-requests"}
    write_json(manifest_path, manifest)

    pane_route = view_pack(root, model["version"], "pane-route-development", "desktop-panes", {
        "report": message("Operator report"),
        "details": message("Report details"),
    }, modules=view_imports(base, model, "desktop-panes"))
    (pane_route / "layout.lua").write_bytes((scripts / "panes.lua").read_bytes())
    manifest_path = pane_route / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    write_json(pane_route / "original.json", manifest)
    manifest["requires"].append("desktop-forms-v1")
    manifest["views"]["choose-report"] = {
        "script": "choose_report.lua", "replaces": "hacker-elite:desktop-pane-form",
    }
    manifest["views"]["report"] = {"script": "report.lua", "desktop_form": True}
    write_json(pane_route / "registered.json", manifest)

    reader_target = "notification-reader-form"
    reader = view_pack(root, model["version"], "reader-route-development", reader_target)
    (reader / "layout.lua").write_bytes((base / model["views"][reader_target]["script"]).read_bytes())
    manifest = json.loads((reader / "manifest.json").read_text())
    write_json(reader / "original.json", manifest)
    manifest["views"]["window"]["script"] = "select_reader.lua"
    manifest["views"]["entry"] = {"script": "entry.lua", "replaces": "hacker-elite:entry"}
    manifest["views"]["reader"] = {"script": "reader.lua"}
    write_json(reader / "registered.json", manifest)

    overlay_target = "desktop-overlay-form"
    overlays = view_pack(root, model["version"], "overlay-route-development", overlay_target,
                         modules=view_imports(base, model, overlay_target))
    (overlays / "layout.lua").write_bytes((base / model["views"][overlay_target]["script"]).read_bytes())
    manifest = json.loads((overlays / "manifest.json").read_text())
    write_json(overlays / "original.json", manifest)
    manifest["requires"].append("desktop-forms-v1")
    manifest["views"]["window"] = {"script": "select_overlay.lua", "replaces": "hacker-elite:desktop-overlay-form"}
    manifest["views"]["launcher"] = {
        "script": "launcher.lua", "desktop_form": True, "desktop_snapshot": "installed-software",
    }
    manifest["views"]["gateway"] = {
        "script": "gateway.lua", "desktop_form": True, "desktop_snapshot": "gateway-layout",
    }
    write_json(overlays / "registered.json", manifest)

    map_target = "desktop-map-form"
    map_view = model["views"]["expanded-map"]
    map_forms = view_pack(root, model["version"], "map-form-development", map_target,
                          modules=view_imports(base, model, "expanded-map"))
    (map_forms / "layout.lua").write_bytes((base / model["views"][map_target]["script"]).read_bytes())
    (map_forms / "base_map.lua").write_bytes((base / map_view["script"]).read_bytes())
    manifest = json.loads((map_forms / "manifest.json").read_text())
    write_json(map_forms / "original.json", manifest)
    manifest["requires"].append("desktop-forms-v1")
    manifest["view_modules"]["base_map"] = {"script": "base_map.lua", "imports": map_view["imports"]}
    manifest["views"]["window"] = {"script": "select_map.lua", "replaces": f"hacker-elite:{map_target}"}
    manifest["views"]["expanded"] = dict(map_view, script="expanded.lua", imports=["base_map"])
    write_json(map_forms / "registered.json", manifest)

    compact = model["views"]["compact-map"]
    (map_forms / "base_compact.lua").write_bytes((base / compact["script"]).read_bytes())
    manifest["view_modules"]["base_compact"] = {"script": "base_compact.lua", "imports": compact["imports"]}
    del manifest["views"]["expanded"]
    manifest["views"]["compact"] = dict(compact, script="compact.lua", imports=["base_compact"])
    write_json(map_forms / "compact.json", manifest)

    map_requests = view_pack(root, "0.1.0", "map-requests-development", "desktop-map-requests")
    (map_requests / "layout.lua").write_bytes((scripts / "map_requests.lua").read_bytes())

    panes = view_pack(root, "0.1.0", "map-stacking-panes", "desktop-panes")
    alternate = Path(__file__).parent / "fixtures/view-packs/alternate-panes/src/app/desktop_panes.lua"
    (panes / "layout.lua").write_bytes(alternate.read_bytes())

    map_stacking = view_pack(root, "0.1.0", "map-stacking-front", "desktop-map-stacking")
    (map_stacking / "layout.lua").write_text("""
local order = {expanded = "local-pane dialler map", compact = "dialler"}
return {order = function(mode) return assert(order[mode]) end}
""", encoding="utf-8")
    map_events = view_pack(root, "0.1.0", "map-events-development", "desktop-overlay-events",
                           modules={"overlay_policy": scripts / "overlay_policy.lua"})
    (map_events / "layout.lua").write_bytes((scripts / "overlay_events.lua").read_bytes())


def layer_fixtures(root, base):
    from view_fixture import view_pack

    order = ("button-flash compact-map toolbar header cpu quicksaves notices remote-page "
             "lan-navigation lan-toolbar local-pane gateway-layout launcher dialler "
             "task-windows simulation tooltips messages")
    for name, layers in [
        ("layer-replacement", f"{order} expanded-map"),
        ("layer-duplicate", f"{order} toolbar"),
        ("layer-omitted", order),
    ]:
        pack = view_pack(root, "0.1.0", name, "desktop-layers")
        (pack / "layout.lua").write_text(f'return {{order = function() return "{layers}" end}}', encoding="utf-8")

    for name, expanded in (
        ("layer-visible", "expanded-map"),
        ("layer-invalid-visible", "expanded-map expanded-map"),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-layers")
        (pack / "layout.lua").write_text(f"""
local function visible(_, expanded_map)
    if expanded_map then return "{expanded}" end
    return "header messages"
end
return {{order = function() return nil end, visible = visible}}
""", encoding="utf-8")

    scripts = base / "src/app/desktop"
    hud = view_pack(root, "0.1.0", "hud-update-development", "desktop-hud-update")
    (hud / "layout.lua").write_bytes((scripts / "hud_update.lua").read_bytes())

    pack = view_pack(root, "0.1.0", "layer-development", "desktop-layers")
    (pack / "layout.lua").write_bytes((scripts / "layers.lua").read_bytes())
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    for name, source, target in (
        ("registration", "context_reload_registration.lua", "context-reload-registration"),
        ("shortcuts", "reload.lua", "desktop-reload"),
        ("trigger", "reload_trigger.lua", "desktop-reload-trigger"),
    ):
        script = f"{name}.lua"
        (pack / script).write_bytes((scripts / source).read_bytes())
        manifest["views"][name] = {"script": script, "replaces": f"hacker-elite:{target}"}
    write_json(manifest_path, manifest)

    overlay_module = {"overlay_policy": scripts / "overlay_policy.lua"}
    pack = view_pack(root, "0.1.0", "stacking-development", "desktop-layers", modules=overlay_module)
    (pack / "layout.lua").write_bytes((scripts / "layers.lua").read_bytes())
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    del manifest["views"]["window"]["imports"]
    for name, source, target in (
        ("stacking", "overlay_stacking.lua", "desktop-overlay-stacking"),
        ("reload-stacking", "reload_stacking.lua", "desktop-reload-stacking"),
        ("shortcuts", "reload.lua", "desktop-reload"),
    ):
        script = f"{name}.lua"
        (pack / script).write_bytes((scripts / source).read_bytes())
        manifest["views"][name] = {"script": script, "replaces": f"hacker-elite:{target}"}
        if name == "stacking":
            manifest["views"][name]["imports"] = list(overlay_module)
    write_json(manifest_path, manifest)

    pack = view_pack(root, "0.1.0", "stacking-task-development", "desktop-overlay-events",
                     modules=overlay_module)
    (pack / "layout.lua").write_bytes((scripts / "overlay_events.lua").read_bytes())
    (pack / "stacking.lua").write_bytes((scripts / "overlay_stacking.lua").read_bytes())
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["stacking"] = {
        "script": "stacking.lua", "replaces": "hacker-elite:desktop-overlay-stacking", "imports": list(overlay_module),
    }
    write_json(manifest_path, manifest)

    task_scripts = base / "src/ui/tasks"
    pack = view_pack(root, "0.1.0", "foreground-development", "task-window-routing",
                     modules={"file_tool_registration": task_scripts / "file_tool_registration.lua"})
    (pack / "layout.lua").write_bytes((task_scripts / "window_routing.lua").read_bytes())

    pack = view_pack(root, "0.1.0", "hud-reload-development", "desktop-reload")
    (pack / "layout.lua").write_bytes((scripts / "reload.lua").read_bytes())
    (pack / "registration.lua").write_bytes((scripts / "hud_reload_registration.lua").read_bytes())
    manifest_path = pack / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["registration"] = {
        "script": "registration.lua",
        "replaces": "hacker-elite:hud-reload-registration",
    }
    write_json(manifest_path, manifest)

    pack = view_pack(root, "0.1.0", "hud-visibility-development", "hud-reload-visibility")
    (pack / "layout.lua").write_bytes((scripts / "hud_reload_visibility.lua").read_bytes())

    layout = view_pack(root, "0.1.0", "stacking-layout", "gateway-layout")
    (layout / "layout.lua").write_text("""
local function open() return "fixture" end

local function compose()
    host.shape("stacking_close", "button", 3, 576, 100, 15, "close", "")
    host.shape("stacking_modal_overlap", "button", 462, 366, 100, 15, "close", "")
    return "form"
end

local function handle(state, action)
    if action == "close" then host.command("close", "") end
    return state
end

return {open = open, compose = compose, handle = handle}
""", encoding="utf-8")

    for name in ("stacking-layout-first", "stacking-invalid", "stacking-recovery", "stacking-recovery-invalid"):
        tasks = "task-windows" if name == "stacking-layout-first" else "launcher launcher"
        policy = view_pack(root, "0.1.0", name, "desktop-overlay-stacking")
        (policy / "layout.lua").write_text(f"""
local orders = {{
    navigation = "launcher dialler gateway-layout",
    ["launcher-requests"] = "launcher dialler gateway-layout",
    gateway = "launcher gateway-layout",
    tasks = "{tasks}",
}}
return {{order = function(phase) return assert(orders[phase]) end}}
""", encoding="utf-8")

        if name in ("stacking-recovery", "stacking-recovery-invalid"):
            manifest_path = policy / "manifest.json"
            manifest = json.loads(manifest_path.read_text())
            manifest["views"]["recovery"] = {
                "script": "recovery.lua", "replaces": "hacker-elite:desktop-overlay-recovery",
            }
            phase = "gateway gateway" if name.endswith("-invalid") else "gateway"
            (policy / "recovery.lua").write_text(f"""
local function order()
    return "launcher gateway-layout dialler"
end

local function event(name)
    if name == "requests" then return "" end
    return "{phase}"
end
return {{order = order, event = event}}
""", encoding="utf-8")
            write_json(manifest_path, manifest)


def early_input_fixtures(root):
    from view_fixture import view_pack

    handlers = "file-tool ip-lookup remote-page composer-edit public-form computer-menu public-service password"
    for name, order in [
        ("early-input-composer", f"composer-enter {handlers}"),
        ("early-input-duplicate", f"composer-enter {handlers} composer-enter"),
    ]:
        pack = view_pack(root, "0.1.0", name, "desktop-early-input")
        (pack / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")

    composer_route = """
local function route(_, _, _, _, operation, snapshot)
    if operation ~= "hacker-elite:mail-composer" then return "" end
    assert(snapshot == "mail-draft")
    return "composer-edit"
end
return {route = route}
"""
    for name in ("local-input-composer", "local-input-development"):
        pack = view_pack(root, "0.1.0", name, "desktop-local-form-input")
        (pack / "layout.lua").write_text(composer_route, encoding="utf-8")

    pack = view_pack(root, "0.1.0", "local-input-invalid", "desktop-local-form-input")
    (pack / "layout.lua").write_text("""
return {route = function(form)
    if form == "composer" then return "unknown" end
    return ""
end}
""", encoding="utf-8")

    for name, action in (("early-remote-controls", "controls"), ("early-remote-invalid", "unavailable")):
        pack = view_pack(root, "0.1.0", name, "desktop-early-remote-form")
        (pack / "layout.lua").write_text(f"""
return {{route = function(kind, enter)
    if kind == "gateway-form" and enter then return "{action}" end
    return "form"
end}}
""", encoding="utf-8")


    pack = view_pack(root, "0.1.0", "early-remote-operation", "desktop-early-remote-form")
    (pack / "layout.lua").write_text("""
local function route(kind, enter, running, operation)
    if kind ~= "gateway-form" or not enter then return "form" end
    if operation == "gateway.restore" then return "controls" end
    assert(operation == "gateway.boot")
    return running and "form" or "ignore"
end
return {route = route}
""", encoding="utf-8")
    manifest = json.loads((pack / "manifest.json").read_text())
    manifest["views"]["restore"] = {"script": "restore.lua", "replaces": "hacker-elite:gateway-login"}
    write_json(pack / "manifest.json", manifest)
    (pack / "restore.lua").write_text("""
local function compose()
    host.text("next_gateway_form", "hacker-elite:desktop.gateway.ok", "button",
        300, 350, 50, 20, "next", "")
    return "form"
end
local function handle(state, action)
    if action == "next" then host.command("dialog", "gateway.boot") end
    return state
end
return {open = function() return "restore" end, compose = compose, handle = handle}
""", encoding="utf-8")


def task_service_fixtures(root):
    from view_fixture import view_pack

    windows = ("gateway-devices security-bypass file-tools voice-analyser ip-lookup agent-directory "
               "revelation-tracker task-panel decypher progress-tools password-breaker tutorial")
    for name, order in (
        ("task-services-cpu-first", f"cpu {windows} stacking"),
        ("task-services-invalid", f"cpu {windows} stacking cpu"),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-task-view-services")
        (pack / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")

    development = view_pack(root, "0.1.0", "task-services-development", "desktop-task-view-services")
    for name, order in (
        ("layout", f"{windows} cpu stacking"),
        ("cpu-first", f"cpu {windows} stacking"),
        ("invalid", f"{windows} cpu stacking cpu"),
    ):
        (development / f"{name}.lua").write_text(
            f'return {{order = function() return "{order}" end}}', encoding="utf-8")
        if name != "layout":
            manifest = json.loads((development / "manifest.json").read_text(encoding="utf-8"))
            manifest["views"]["window"]["script"] = f"{name}.lua"
            write_json(development / f"{name}.json", manifest)

    for name, order in (
        ("cpu-service-legacy", 'return request == "show" and "sync request sync-after-presentation" or "sync"'),
        ("cpu-service-no-reopen", 'return "sync"'),
        ("cpu-service-invalid", 'return pending and "request sync" or "sync"'),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-cpu-service")
        (pack / "layout.lua").write_text(f"""
return {{order = function(request, pending)
    {order}
end}}
""", encoding="utf-8")


def task_presenter_fixtures(root):
    from view_fixture import view_pack

    actions = view_pack(root, "0.1.0", "presenter-actions", "task-window-routing")
    (actions / "layout.lua").write_text("""local function empty() return "" end

local function handle(capability, phase, visible, following, running, kind)
    assert(kind == capability)
    assert(type(following) == "boolean" and type(running) == "boolean")
    if not visible and (phase == "launch" or phase == "reopen") then
        host.command("show", host.registered_view())
    elseif capability == "file-copier" and visible then
        if phase == "focus" then host.command("raise", "") end
        if phase == "reopen" then host.command("select-and-raise", "") end
        if phase == "close" then host.command("select", "") end
    end
    return capability
end

return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")

    for name, route in (
        ("presenter-registered", 'return offered'),
        ("presenter-reopen", 'return phase == "reopen" and offered or ""'),
        ("presenter-attach", 'return phase == "attach" and offered or ""'),
        ("presenter-capability", 'return "gateway-device"'),
        ("presenter-invalid-reopen", 'return phase == "reopen" and "file-tool" or offered'),
        ("presenter-invalid", 'return "file-tool"'),
        ("presenter-invalid-role", 'return offered'),
        ("presenter-no-role", 'return offered'),
    ):
        pack = view_pack(root, "0.1.0", name, "task-window-presenter")
        (pack / "layout.lua").write_text(f"""
return {{select = function(title, phase, _, offered, ...)
    assert(title == "Motion_Sensor" and offered == "motion-sensor" and select("#", ...) == 0)
    {route}
end}}
""", encoding="utf-8")
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        role = {
            "presenter-attach": "fixture.indicator",
            "presenter-capability": "fixture.indicator",
            "presenter-invalid-role": "invalid role",
            "presenter-no-role": "",
        }.get(name, "motion-sensor")
        if role != "motion-sensor":
            manifest["views"]["role"] = {
                "script": "role.lua", "replaces": "hacker-elite:task-window-role",
            }
            (pack / "role.lua").write_text(f"""
return {{resolve = function(native)
    if native == "motion-sensor" then return "{role}" end
    return native
end}}
""", encoding="utf-8")
        if name == "presenter-attach":
            manifest["views"]["attachment-selection"] = {
                "script": "attachment_selection.lua", "replaces": "hacker-elite:desktop-task-attachment-selection",
            }
            (pack / "attachment_selection.lua").write_text("""
return {select = function(count)
    for index = 1, count do
        assert(host.task_kind(index) == "fixture.indicator")
        host.attach_task(index)
    end
    return nil
end}
""", encoding="utf-8")
        manifest["views"]["attachment"] = {
            "script": "attachment.lua",
            "replaces": "hacker-elite:desktop-task-view-attachment",
        }
        if name not in ("presenter-invalid", "presenter-invalid-role", "presenter-no-role"):
            manifest["views"]["sensor"] = {"script": "sensor.lua"}
            manifest["views"]["registration"] = {
                "script": "registration.lua",
                "replaces": "hacker-elite:task-window-registration",
            }
            (pack / "registration.lua").write_text(f"""
return {{resolve = function(presenter)
    assert(presenter == "{role}")
    return "{name}:sensor"
end}}
""", encoding="utf-8")
            sensor = """
local function compose(_, instance)
    host.region("motionsensor_main " .. instance, 303, 24, 40, 5, "cancel", "")
    host.paint_box("active-outline", 0x88ffff)
    return "window"
end
local function handle(state, phase)
    if phase == "cancel" then
        host.command("close", "")
    else
        host.appearance(0x224466, "hacker-elite:gateway.devices.ui.sensor.tooltip")
    end
    return state
end
return { open = function() return "sensor" end, compose = compose, handle = handle }
"""
            (pack / "sensor.lua").write_text(sensor, encoding="utf-8")
            if name == "presenter-capability":
                manifest["views"]["binding"] = {
                    "script": "binding.lua", "replaces": "hacker-elite:task-window-presenter-binding",
                }
                manifest["views"]["routing"] = {
                    "script": "routing.lua", "replaces": "hacker-elite:task-window-routing",
                }
                (pack / "binding.lua").write_text("""
return {resolve = function(kind, requested, phase, visible)
    assert(kind == "motion-sensor" and requested == "gateway-device")
    host.command(requested, phase == "reopen" and visible and "fixture.changed" or "fixture.motion")
    return nil
end}
""", encoding="utf-8")
                (pack / "routing.lua").write_text("""
local function handle(capability, phase, visible, _, _, role)
    assert(capability == "fixture.motion" and role == "fixture.indicator")
    if phase == "close" then
        assert(visible)
        host.command("close", "")
    elseif not visible then
        host.command("show", host.registered_view())
    end
    return capability
end
local function empty() return "" end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
            if name == "presenter-reopen":
                manifest["views"]["binding"] = {
                    "script": "binding.lua", "replaces": "hacker-elite:task-window-presenter-binding",
                }
                manifest["views"]["role"] = {
                    "script": "role.lua", "replaces": "hacker-elite:task-window-role",
                }
                (pack / "binding.lua").write_text("""
return {resolve = function(kind, requested)
    assert(kind == "motion-sensor" and requested == kind)
    host.command("gateway-device", "gateway.device")
    return nil
end}
""", encoding="utf-8")
                (pack / "role.lua").write_text("return {resolve = function(kind) return kind end}", encoding="utf-8")
                (pack / "sensor_reload.lua").write_text(sensor.replace("303, 24", "312, 24"), encoding="utf-8")
                reload_manifest = copy.deepcopy(manifest)
                reload_manifest["views"]["sensor"]["script"] = "sensor_reload.lua"
                reload_manifest["views"]["reload-registration"] = {
                    "script": "reload_registration.lua", "replaces": "hacker-elite:context-reload-registration",
                }
                reload_manifest["views"]["reload-shortcuts"] = {
                    "script": "reload_shortcuts.lua", "replaces": "hacker-elite:desktop-reload",
                }
                (pack / "reload_registration.lua").write_text("""
return {resolve = function(owner, operation, snapshot)
    if owner == "task" then
        assert(operation == "presenter-reopen:sensor" and snapshot == "")
        return "device-window"
    end
    if owner == "pane" then
        assert(operation ~= "" and snapshot == "gateway-hardware")
        return "device-pane"
    end
    return owner
end}
""", encoding="utf-8")
                (pack / "reload_shortcuts.lua").write_text("""
local function empty() return "" end
local function handle(shift, control, alt, ...)
    if shift and alt and not control then return "layers" end
    local target = control and "device-pane" or "device-window"
    for _, id in ipairs({...}) do
        if id == target then return target end
    end
    return ""
end
return {open = empty, compose = empty, handle = handle}
""", encoding="utf-8")
                write_json(pack / "reload.json", reload_manifest)
        write_json(manifest_path, manifest)
        (pack / "attachment.lua").write_text(
            'return {attach = function(kind) return kind == "links" and "attach" or "keep" end}',
            encoding="utf-8",
        )

    for name, selection in (
        ("presenter-file-alias", "return kind"),
        ("presenter-file-attach-alias", 'return phase == "launch" and "" or kind'),
    ):
        pack = view_pack(root, "0.1.0", name, "task-window-presenter")
        (pack / "layout.lua").write_text(
            f'return {{select = function(_, phase, _, kind) {selection} end}}', encoding="utf-8")
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        manifest["views"]["attachment"] = {
            "script": "attachment.lua", "replaces": "hacker-elite:desktop-task-view-attachment",
        }
        write_json(manifest_path, manifest)
        (pack / "attachment.lua").write_text(
            'return {attach = function(kind) return kind == "links" and "attach" or "keep" end}', encoding="utf-8")


def task_input_fixtures(root):
    from view_fixture import view_pack

    for name, order in (("task-input-second", "2"), ("task-input-invalid", "1 1")):
        pack = view_pack(root, "0.1.0", name, "task-window-input")
        (pack / "layout.lua").write_text(f"""
return {{order = function(slot, kind, modal, ...)
    local count = select("#", ...)
    if slot == "ip-lookup" and kind == "key" and not modal and count == 2 then
        local first, second = ...
        assert(first == "ip-lookup" and second == "ip-lookup")
        return "{order}"
    end
    return count == 2 and "1 2" or "1"
end}}
""", encoding="utf-8")


def header_reload_fixture(root):
    name = "compact-header"
    reload_fixture(root, name)
    pack = root / name
    manifest = json.loads((pack / "invalid.json").read_text())
    script = pack / manifest["views"][name]["script"]
    script.write_text("""
return {
    open = function() return "invalid" end,
    handle = function() return "" end,
    compose = function()
        host.shape("partial", "panel", 100, 110, 160, 40, "", "")
        host.refresh_fields(0, true, false)
        host.refresh_fields(0, false, true)
        return "form"
    end,
}
""", encoding="utf-8")

    replacement = json.loads((pack / "replacement.json").read_text())
    replacement["requires"].append("messageformat-v1")
    replacement["default_locale"] = "en"
    replacement["catalogs"] = {"en": "en.json"}
    write_json(pack / "en.json", {
        "format_version": 1,
        "locale": "en",
        "messages": {"address": {"format": "icu-mf1", "text": "Node {address}", "arguments": {"address": "string"}}},
    })
    view = replacement["views"][name]
    source = (pack / view["script"]).read_text(encoding="utf-8")
    captions = source.replace('host.bind_caption("location")', 'host.location_caption("compact-header:address")')
    captions = captions.replace('host.bind_caption("date")', 'host.date_caption("hacker-elite:calendar.short", false)')
    for label, layout in (
        ("caption-format", captions),
        ("caption-format-invalid", captions.replace("calendar.short", "calendar.long")),
        ("missing-action-error", captions.replace("hacker-elite:desktop.clock.failed", "compact-header:missing-error")),
    ):
        view["script"] = label + ".lua"
        (pack / view["script"]).write_text(layout, encoding="utf-8")
        write_json(pack / (label + ".json"), replacement)

    view["script"] = "src/ui/widgets/renamed_months.lua"
    for label, first in (("renamed-months", 1), ("missing-month", 2)):
        months = {f"month{i}": f"Month {i:02d}" for i in range(first, 13)}
        catalog = label + "-en.json"
        replacement["catalogs"] = {"en": catalog}
        write_json(pack / catalog, {"format_version": 1, "locale": "en", "messages": months})
        write_json(pack / (label + ".json"), replacement)


def input_reload_fixtures(root, base):
    scripts = base / "src/app/desktop"
    software = root / "graphics/software"
    software.mkdir(exist_ok=True)
    (software / "go.tif").write_bytes(tiff(20, 15, 3, bytes([80, 160, 30]) * 20 * 15))
    attachment = view_pack(root, "0.1.0", "task-attachment-development", "desktop-task-view-attachment")
    (attachment / "layout.lua").write_text('return {attach = function() return "keep" end}')
    manifest_path = attachment / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    for name, source in (
        ("lifecycle", 'return {admit = function(phase) return phase ~= "service" end}'),
        ("selection", "return {select = function() return nil end}"),
    ):
        script = f"{name}.lua"
        manifest["views"][name] = {"script": script, "replaces": f"hacker-elite:desktop-task-attachment-{name}"}
        (attachment / script).write_text(source, encoding="utf-8")
    write_json(manifest_path, manifest)
    services = view_pack(root, "0.1.0", "early-services-development", "desktop-early-input-services")
    (services / "layout.lua").write_bytes((scripts / "early_input_service_order.lua").read_bytes())
    recovery = view_pack(root, "0.1.0", "early-services-recovery-fixture", "desktop-early-input-services")
    (recovery / "layout.lua").write_text(
        'return {order = function() return "consume-actions consume-actions" end}', encoding="utf-8")
    manifest_path = recovery / "manifest.json"
    manifest = json.loads(manifest_path.read_text())
    manifest["views"]["recovery"] = {
        "script": "recovery.lua", "replaces": "hacker-elite:desktop-early-input-services-recovery",
    }
    (recovery / "recovery.lua").write_text("""
return {order = function(route)
  if route == "ip-lookup" then return "task-views consume-actions report-errors" end
  return "consume-actions report-errors"
end}
""", encoding="utf-8")
    write_json(manifest_path, manifest)
    modules = {"desktop_input_order": scripts / "input_order.lua"}
    for name in ("early-input-development", "form-input-development", "post-input-development"):
        pack = view_pack(root, "0.1.0", name, "desktop-early-input", modules=modules)
        (pack / "layout.lua").write_bytes((scripts / "early_input.lua").read_bytes())
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        shared = "form_input_routes"
        (pack / f"{shared}.lua").write_bytes((scripts / f"{shared}.lua").read_bytes())
        manifest["view_modules"][shared] = {"script": f"{shared}.lua"}
        for part in ("form_input", "form_input_recovery", "fallback_input", "input_followup",
                     "input_preparation", "input_order_policy"):
            script = f"{part}.lua"
            (pack / script).write_bytes((scripts / script).read_bytes())
            manifest["views"][part.replace("_", "-")] = {
                "script": script, "replaces": f"hacker-elite:desktop-{part.replace('_', '-')}",
                "imports": [shared if part in ("form_input", "form_input_recovery") else "desktop_input_order"],
            }
        write_json(manifest_path, manifest)


def form_input_fixtures(root):
    from view_fixture import view_pack

    for name, action in (("form-input-controls", "controls"), ("form-input-invalid", "foreign-form")):
        pack = view_pack(root, "0.1.0", name, "desktop-form-input")
        (pack / "layout.lua").write_text(
            f'return {{route = function(owner) assert(owner == "links"); return "{action}" end}}', encoding="utf-8")

    for name, action in (("form-input-recovery", "controls"), ("form-input-recovery-invalid", "foreign-form")):
        pack = view_pack(root, "0.1.0", name, "desktop-form-input")
        (pack / "layout.lua").write_bytes((root / "form-input-invalid/layout.lua").read_bytes())
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        manifest["views"]["recovery"] = {
            "script": "recovery.lua", "replaces": "hacker-elite:desktop-form-input-recovery",
        }
        (pack / "recovery.lua").write_text(f"""
return {{route = function(owner, _, _, _, operation)
    assert(owner == "links" and operation == "gateway.links")
    return "{action}"
end}}
""", encoding="utf-8")
        write_json(manifest_path, manifest)

    pack = view_pack(root, "0.1.0", "form-input-operation", "desktop-form-input")
    (pack / "layout.lua").write_text("""
local function route(_, enter, _, _, operation)
    if operation == "gateway.links" and enter then return "controls" end
    return "form"
end
return {route = route}
""", encoding="utf-8")

    for name, order in (
        ("fallback-controls-first", "controls form"),
        ("fallback-invalid", "form form"),
        ("fallback-recovery-controls-first", "form form"),
    ):
        pack = view_pack(root, "0.1.0", name, "desktop-fallback-input")
        (pack / "layout.lua").write_text(f'return {{order = function() return "{order}" end}}', encoding="utf-8")
        manifest_path = pack / "manifest.json"
        manifest = json.loads(manifest_path.read_text())
        if name == "fallback-invalid":
            for phase in ("preparation", "followup"):
                script = f"{phase}.lua"
                manifest["views"][phase] = {
                    "script": script, "replaces": f"hacker-elite:desktop-input-{phase}",
                }
                (pack / script).write_text('return {order = function() return "" end}', encoding="utf-8")
        else:
            manifest["views"]["form"] = {"script": "form.lua", "replaces": "hacker-elite:desktop-form-input"}
            if name == "fallback-recovery-controls-first":
                manifest["views"]["recovery"] = {
                    "script": "recovery.lua", "replaces": "hacker-elite:desktop-input-order-policy",
                }
                (pack / "recovery.lua").write_text("""
return {order = function(phase)
    assert(phase == "fallback")
    return "controls form"
end}
""", encoding="utf-8")
            (pack / "form.lua").write_text("""
return {route = function(owner, _, _, modal)
    assert(owner == "links" and not modal, "Form received an event claimed by the modal")
    return "form"
end}
""", encoding="utf-8")
        write_json(manifest_path, manifest)


def app_checks(app, root, data, base):
    from navigation_fixture import RETIRED_FEATURES
    profiles = root / "active"
    before = {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
    preferences = root / "desktop-app-preferences"
    preferences.mkdir()
    args = [app, "--smoke-test", "--login", "macos", str(root), data, base,
            "--profiles", str(profiles), "--preferences", str(preferences),
            "--fallback", str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf")]
    result = subprocess.run(returning_agent_command(args), cwd=root, capture_output=True, encoding="utf-8", timeout=40)
    assert result.returncode == 0 and not result.stderr, result.stderr
    for feature in [*RETIRED_FEATURES, "target"]:
        result = subprocess.run(returning_agent_command(args + ["--pack", str(root / ("desktop-retired-" + feature))]),
                                cwd=root, capture_output=True, encoding="utf-8", timeout=40)
        expected = "desktop.navigation" if feature == "target" else feature
        assert result.returncode == 1 and expected in result.stderr, result.stderr
    assert before == {p: (p.read_bytes(), p.stat().st_mtime_ns) for p in profiles.rglob("*") if p.is_file()}
    assert_returning_agent_preferences(preferences)
    print("App startup/close, thirteen retired navigation features and replacement rejection passed")


if __name__ == "__main__":
    contract, data, base = [str(Path(x).resolve()) for x in sys.argv[1:4]]
    with tempfile.TemporaryDirectory(prefix="hacker élite desktop ") as temp:
        fixtures(Path(temp), Path(base))
        result = subprocess.run(
            [
                contract,
                temp,
                data,
                base,
                str(Path(__file__).parent.resolve() / "fixtures/pseudo-fallback.ttf"),
                *(flag for flag in ("--frontend", "--direct", "--autosave", "--core",
                                    "--recovery", "--gateway", "--clock") if flag in sys.argv),
            ],
            cwd=temp,
            capture_output=True,
            encoding="utf-8",
            timeout=420,
            check=False,
        )
        assert "desktop-private-key" not in result.stdout + result.stderr
        print(result.stdout, end="")
        if result.returncode:
            raise RuntimeError(result.stderr)
        if "--runner" in sys.argv:
            runner = Path(sys.argv[sys.argv.index("--runner") + 1]).resolve()
            tests = Path(__file__).parent.resolve()
            args = [runner, temp, data, base, tests / "fixtures/pseudo-fallback.ttf"]
            if "--gateway" not in sys.argv:
                request_order_fixtures(Path(temp), Path(base))
                local_form_fixture(Path(temp))
                local_action_fixture(Path(temp))
                local_toolbar_fixtures(Path(temp))
                action = [*args, temp, tests / "lua/scenarios/local_pack_action.lua"]
                subprocess.run([*action, "--case", "local_pack_action"], cwd=temp, check=True, timeout=120)
                subprocess.run([*action, "--resume", "local_pack_action"], cwd=temp, check=True, timeout=120)
                subprocess.run([*action, "--case", "local_pack_toolbar"], cwd=temp, check=True, timeout=120)
                local_refresh_fixture(Path(temp))
                subprocess.run([*action, "--case", "pane_refresh_identity"], cwd=temp, check=True, timeout=120)
                pack = Path(temp) / "pane-action-rules"
                (pack / "manifest.json").write_bytes((pack / "refresh-policy.json").read_bytes())
                subprocess.run([*action, "--case", "pane_refresh_policy"], cwd=temp, check=True, timeout=120)
                subprocess.run([*args, tests / "fixtures/view-packs", tests / "lua/scenarios/desktop_panes.lua"],
                               cwd=temp, check=True, timeout=120)
                header_reload_fixture(Path(temp))
                subprocess.run([*args, temp, tests / "lua/scenarios/hud_header_reload.lua"],
                               cwd=temp, check=True, timeout=120)
                layer_fixtures(Path(temp), Path(base))
                subprocess.run([*args, temp, tests / "lua/scenarios/desktop_layers.lua"],
                               cwd=temp, check=True, timeout=120)
                early_input_fixtures(Path(temp))
                input_reload_fixtures(Path(temp), Path(base))
                subprocess.run([*args, temp, tests / "lua/scenarios/desktop_early_input.lua"],
                               cwd=temp, check=True, timeout=120)
                form_input_fixtures(Path(temp))
                subprocess.run([*args, temp, tests / "lua/scenarios/desktop_form_input.lua"],
                               cwd=temp, check=True, timeout=120)
                task_service_fixtures(Path(temp))
                subprocess.run([*args, temp, tests / "lua/scenarios/desktop_task_view_services.lua"],
                               cwd=temp, check=True, timeout=120)
                task_presenter_fixtures(Path(temp))
                subprocess.run([*args, temp, tests / "lua/scenarios/desktop_task_presenter.lua"],
                               cwd=temp, check=True, timeout=120)
                task_input_fixtures(Path(temp))
                subprocess.run([*args, temp, tests / "lua/scenarios/desktop_task_window_input.lua"],
                               cwd=temp, check=True, timeout=120)
            if "--core" not in sys.argv:
                gateway_dialog_fixtures(Path(temp), Path(base))
                gateway_open_fixtures(Path(temp), Path(base))
                gateway_tutorial_fixtures(Path(temp), Path(base))
                gateway_links_map_fixtures(Path(temp), Path(base))
                reload_fixture(Path(temp), "prompt")
                subprocess.run([*args, temp, tests / "lua/scenarios/gateway_dialogs.lua"],
                               cwd=temp, check=True, timeout=120)
        if "--app" in sys.argv:
            app_checks(str(Path(sys.argv[sys.argv.index("--app") + 1]).resolve()), Path(temp), data, base)
