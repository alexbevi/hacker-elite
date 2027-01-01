-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("entry", "hacker-elite:entry", "")
    host.test("navigation", "hacker-elite:desktop-panes", "")
    host.test("overlays", "hacker-elite:desktop-panes", "")
    host.test("replacement", "hacker-elite:desktop-panes", "alternate-panes")
    host.test("pane_forms", "hacker-elite:desktop-pane-form", "")
    host.test("pane_phases", "hacker-elite:desktop-pane-phase", "")
    host.test("pane_retention", "hacker-elite:desktop-pane-retention", "")
    host.test("gateway_loss_pane", "hacker-elite:gateway-loss-pane", "")
    host.test("overlay_forms", "hacker-elite:desktop-overlay-form", "")
    host.test("reader_forms", "hacker-elite:notification-reader-form", "")
    host.test("map_forms", "hacker-elite:desktop-map-form", "")
    host.test("map_requests", "hacker-elite:desktop-map-requests", "")
    host.test("lan_view_request", "hacker-elite:desktop-lan-view-request", "")
    host.test("gateway_dialog", "hacker-elite:gateway-dialog-destination", "")
    host.test("gateway_open", "hacker-elite:gateway-open-destination", "")
    host.test("gateway_tutorial", "hacker-elite:gateway-tutorial-destination", "")
    return nil
end

local function entry()
    assert(host.lookup("desktop.panes") == "hacker-elite:desktop-panes")
    assert(host.event("desktop.panes", "action", "reply", 0, 0, false) == "reply")
    assert(host.observe("desktop.panes", "form") == "none")
    return nil
end

local function expect(action, current, overlay, launcher, command, argument)
    local state = host.open()
    local result = host.context(state, action, launcher, current, overlay)
    assert(host.command() == command and host.argument() == (argument or ""), action)
    assert(result == (command == "" and "" or state))
end

local analysis = "hacker-elite:connection-analysis"
local composer = "hacker-elite:mail-composer"
local finance = "hacker-elite:finance-pane"
local hardware = "hacker-elite:hardware-pane"
local layout = "hacker-elite:gateway-layout"
local launcher = "hacker-elite:software-launcher"
local memory = "hacker-elite:memory-pane"
local status = "hacker-elite:status-pane"

local function navigation()
    expect(hardware, finance, "compact", false, "show", hardware)
    expect(memory, finance, "compact", false, "show", memory)
    expect(status, finance, "compact", false, "show", status)
    expect(finance, "message", "compact", false, "show", finance)
    expect(analysis, status, "expanded", false, "show", analysis)
    expect("none", finance, "expanded", false, "close")
    expect("close", "mission", "compact", true, "close")
    expect("mission", "message", "compact", true, "notification")
    expect("reply", "mission", "compact", false, "reply", composer)
    expect(launcher, memory, "compact", false, "launcher", launcher)
    expect(launcher, memory, "compact", true, "launcher")
    expect("unknown", "none", "compact", false, "")
    return nil
end

local function overlays()
    expect("expand", composer, "compact", false, "expand", "retire")
    expect("expand", "none", "layout", false, "")
    expect("collapse", hardware, "expanded", false, "compact")
    expect("collapse", "none", "compact", false, "")
    expect("layout", hardware, "expanded", false, "layout", layout)
    expect("layout", hardware, "layout", false, "")
    expect("close-layout", status, "layout", false, "compact")
    expect("close-layout", "none", "expanded", false, "")
    return nil
end

local function replacement()
    expect(hardware, "none", "compact", false, "show", status)
    expect(hardware, status, "compact", false, "")
    expect("expand", composer, "compact", false, "expand", "keep")
    expect("mission", composer, "compact", false, "layout-keep", layout)
    return nil
end

local function pane_forms()
    assert(host.step_text("handle", analysis, "show") == analysis)
    assert(host.step_text("handle", finance, "show") == finance)
    assert(host.step_text("handle", hardware, "show") == hardware)
    assert(host.step_text("handle", memory, "show") == memory)
    assert(host.step_text("handle", status, "show") == status)
    assert(host.step_text("handle", composer, "show") == composer)
    assert(host.step_text("handle", composer, "reply") == composer)
    assert(host.step_text("handle", "unknown", "show") == "")
    return nil
end

local function pane_phases()
    assert(host.step_text("handle", analysis, "connection-systems") == "shell")
    assert(host.step_text("handle", finance, "player-accounts") == "before-layout")
    assert(host.step_text("handle", "fixture:accounts", "player-accounts") == "before-layout")
    assert(host.step_text("handle", memory, "gateway-files") == "after-layout")
    assert(host.step_text("handle", "pane.mail", "") == "after-layout")
    return nil
end

local function gateway_loss_pane()
    assert(host.step_text("handle", "gateway-hardware", "disconnected") == "close")
    assert(host.step_text("handle", "connection-systems", "disconnected") == "close")
    assert(host.step_text("handle", "agent-status", "disconnected") == "keep")
    assert(host.step_text("handle", "gateway-files", "disconnected") == "keep")
    assert(host.step_text("handle", "player-accounts", "disconnected") == "keep")
    assert(host.step_text("handle", "mail-draft", "disconnected") == "keep")
    return nil
end

local function pane_retention()
    assert(host.decision_two_strings(composer, "mail-draft") == "draft")
    assert(host.decision_two_strings("fixture:composer", "mail-draft") == "draft")
    assert(host.decision_two_strings(memory, "gateway-files") == "memory")
    assert(host.decision_two_strings(hardware, "gateway-hardware") == "discard")
    assert(host.decision_two_strings("fixture:form", "") == "discard")
    return nil
end

local function overlay_forms()
    assert(host.step_text("handle", launcher, "compact") == launcher)
    assert(host.step_text("handle", launcher, "layout") == launcher)
    assert(host.step_text("handle", layout, "expanded") == layout)
    assert(host.step_text("handle", layout, "compact") == layout)
    assert(host.step_text("handle", "unknown", "compact") == "")
    return nil
end

local function reader_forms()
    assert(host.step_text("handle", "message", "mission") == "pane.mail")
    assert(host.step_text("handle", "mission", "message") == "pane.mission")
    assert(host.step_text("handle", "unknown", "none") == "")
    return nil
end

local function map_forms()
    assert(host.step_text("handle", "compact", "disconnected") == "hacker-elite:compact-map")
    assert(host.step_text("handle", "compact", "connected") == "hacker-elite:compact-map")
    assert(host.step_text("handle", "expanded", "disconnected") == "hacker-elite:expanded-map")
    assert(host.step_text("handle", "expanded", "connected") == "hacker-elite:expanded-map")
    assert(host.step_text("handle", "unknown", "disconnected") == "")
    return nil
end

local function map_requests()
    for _, source in ipairs({ "compact", "expanded" }) do
        for _, overlay in ipairs({ "compact", "expanded", "layout" }) do
            assert(host.step_text("handle", source, overlay) == (source == overlay and "deliver" or ""))
        end
    end
    return nil
end

local function lan_view_request()
    assert(host.step_conditions("handle", true, true, true, true, false) == "")
    assert(host.step_conditions("handle", false, true, true, false, true) == "retained:open")
    assert(host.step_conditions("handle", false, true, false, true, false) == "retained:close")
    assert(host.step_conditions("handle", false, false, true, false, false) == "remote:open")
    assert(host.step_conditions("handle", false, false, true, false, true) == "remote:close")
    assert(host.step_conditions("handle", false, false, false, false, false) == "")
    return nil
end

local function gateway_dialog()
    local source = "gateway.boot"
    assert(host.handle(source, "gateway.setup", false) == source)
    assert(host.command() == "form" and host.argument() == "gateway.setup")
    assert(host.handle(source, "", false) == "" and host.command() == "")
    assert(host.handle(source, string.rep("x", 129), false) == "" and host.command() == "")
    assert(host.handle(source, "gateway.setup", true) == "" and host.command() == "")
    return nil
end

local function gateway_open()
    local state = "gateway.restore"
    assert(host.handle(state, "gateway.links", false) == state)
    assert(host.command() == "saved-links" and host.argument() == "")
    assert(host.handle(state, "public-server.menu", true) == state)
    assert(host.command() == "public-server" and host.argument() == "public-server.menu")
    assert(host.handle(state, "unknown", false) == "" and host.command() == "")
    return nil
end

local function gateway_tutorial()
    local state = "gateway.setup"
    assert(host.handle(state, "gateway.links", false) == state)
    assert(host.command() == "saved-links" and host.argument() == "tutorial")
    assert(host.handle(state, "gateway.links", true) == "" and host.command() == "")
    assert(host.handle(state, "unknown", false) == "" and host.command() == "")
    return nil
end

return {
    cases = cases, entry = entry, navigation = navigation, overlays = overlays,
    replacement = replacement, pane_forms = pane_forms, pane_phases = pane_phases, pane_retention = pane_retention,
    overlay_forms = overlay_forms,
    gateway_dialog = gateway_dialog, gateway_open = gateway_open, gateway_tutorial = gateway_tutorial,
    lan_view_request = lan_view_request, reader_forms = reader_forms, map_forms = map_forms, map_requests = map_requests, gateway_loss_pane = gateway_loss_pane,
}
