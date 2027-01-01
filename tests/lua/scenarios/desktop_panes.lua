-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    for _, name in ipairs({ "panes", "notifications", "overlays", "failed_map", "failed_pane" }) do
        host.scenario(name, "en", "", "", "", 12345, false)
    end
    for _, name in ipairs({ "redirect", "keep", "invalid_reply", "missing_upgrade", "invalid_overlay" }) do
        host.scenario(name, "en", "alternate-panes", "", "", 12345, false)
    end
    host.scenario("invalid_form", "en", "alternate-pane-form", "", "", 12345, false)
    host.scenario("collection_forms", "en", "alternate-pane-form", "", "", 12345, false)
    host.scenario("inspection_form", "en", "alternate-pane-form", "", "", 12345, false)
    host.scenario("editor_route", "en", "alternate-editor-route", "", "", 12345, false)
    host.scenario("invalid_map_form", "en", "alternate-pane-form", "", "", 12345, false)
    host.scenario("notification_actions", "en", "notification-actions", "", "", 12345, false)
    host.scenario("stale_notification_action", "en", "notification-actions", "requests-local-first", "", 12345, false)
    host.scenario("shell_order", "en", "", "", "", 12345, false)
    host.scenario("shell_reordered", "en", "shell-notifications-first", "", "", 12345, false)
    host.scenario("shell_invalid", "en", "shell-invalid-order", "", "", 12345, false)
    host.scenario("request_order", "en", "", "", "", 12345, false)
    host.scenario("request_order_replaced", "en", "requests-local-first", "", "", 12345, false)
    host.scenario("request_order_invalid", "en", "requests-invalid-order", "", "", 12345, false)
    host.scenario("pane_route_reload", "en", "", "", "pane-route-development", 12345, false)
    host.scenario("reader_route_reload", "en", "", "", "reader-route-development", 12345, false)
    host.scenario("overlay_route_reload", "en", "", "", "overlay-route-development", 12345, false)
    host.scenario("request_orders_reload", "en", "", "", "requests-development", 12345, false)
    host.scenario("map_request_reload", "en", "", "", "map-requests-development", 12345, false)
    host.scenario("map_form_reload", "en", "", "", "map-form-development", 12345, false)
    host.scenario("compact_map_form_reload", "en", "", "", "map-form-development", 12345, false)
    host.scenario("stale_map_request", "en", "requests-local-first", "", "", 12345, false)
    host.scenario("map_stack_default", "en", "map-stacking-panes", "", "", 12345, false)
    host.scenario("map_stack_replaced", "en", "map-stacking-panes", "map-stacking-front", "", 12345, false)
    host.scenario("map_stack_events_reload", "en", "map-stacking-panes", "map-stacking-front",
                  "map-events-development", 12345, false)
    host.scenario("pane_phase_reordered", "en", "pane-phase", "", "", 12345, false)
    host.scenario("pane_phase_invalid", "en", "pane-phase", "", "", 12345, false)
    host.scenario("pane_retention", "en", "pane-retention", "", "", 12345, false)
    host.scenario("pack_form", "en", "", "", "local-form", 12345, false)
    return nil
end

local function click(id)
    host.mouse(id, false)
end

local function closed(id)
    assert(not host.exists(id) and not host.modal())
    assert(host.sounds("sounds/close.wav", 25) == 1)
end

local small, large = "worldmap_smallmap", "worldmap_largemap"
local body = "sendmail_body box"
local message, mission = "hud_message 0", "hud_mission 0"
local check = {}

function check.panes()
    click("hud_memory")
    local memory = host.control("memory_title")
    click("hud_software")
    assert(host.exists("hud_swmenu 1") and host.control("memory_title") == memory)
    click("hud_software")
    assert(not host.exists("hud_swmenu 1") and host.control("memory_title") == memory)
    click("memory_title")
    closed("memory_title")
    click("hud_status")
    assert(host.exists("status_title"))
    host.activate_retired(memory)
    host.tick(1)
    click("status_title")
    closed("status_title")
    click("hud_hardware")
    assert(host.exists("hw_title"))
    click("hud_hardware")
    closed("hw_title")
end

function check.notifications()
    click(message)
    local old = host.control("email_reply")
    host.activate("email_reply")
    click(mission)
    assert(host.exists("mission_title") and not host.exists("email_title"))
    assert(not host.exists(body), "A queued reply escaped its retired reader")
    host.activate_retired(old)
    host.tick(1)
    assert(host.exists("mission_title") and not host.exists(body))
    click(mission)
    closed("mission_title")
    click(message)
    click("email_close")
    closed("email_title")
    click(message)
    click("email_reply")
    assert(host.exists(body) and not host.exists("email_title"))
    click("hud_sendmail")
    closed(body)
end

function check.notification_actions()
    click(mission)
    assert(host.exists("status_title") and not host.exists("mission_title"))
    click(message)
    assert(host.exists("email_title") and not host.exists("status_title"))
    click(message)
    assert(host.exists("status_title") and not host.exists("email_title"))
end

function check.stale_notification_action()
    click(message)
    local count = host.fact("messages")
    host.activate(message)
    host.activate("email_delete")
    host.tick(1)
    assert(host.fact("messages") == count - 1, "The reader deletion did not publish")
    assert(not host.exists("status_title") and not host.exists("email_title"),
        "A stale notification routed after its message was deleted")
end

local function queued_shell_requests()
    host.activate("hud_sendmail")
    host.activate(message)
end

local function shell_order(notifications_first)
    queued_shell_requests()
    assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
    host.point_at("msgbox_close")
    assert(host.modal() and not host.exists(body) and not host.exists("email_title"))
    host.dismiss()
    host.point_at("hud_sendmail")
    assert(not host.exists(body) and not host.exists("email_title"), "Blocked requests survived the modal")

    queued_shell_requests()
    host.point_at("hud_sendmail")
    assert(host.exists(body) == notifications_first)
    assert(host.exists("email_title") ~= notifications_first)
    assert(not host.modal() and host.diagnostic() == "")
end

function check.shell_order()
    assert(host.diagnostic() == "")
    shell_order(false)
end

function check.shell_reordered()
    assert(host.diagnostic() == "")
    shell_order(true)
end

function check.shell_invalid()
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Invalid Desktop shell request order"), diagnostic)
    shell_order(false)
end

local function competing_requests(local_first, flush)
    host.set("speed", 0)
    click(message)
    assert(host.exists("email_title"))
    local count = host.fact("messages")
    local function queue()
        host.activate("email_delete")
        host.activate(mission)
        assert(host.fact("messages") == count and host.exists("email_title"))
    end

    queue()
    assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
    host.tick(1)
    assert(host.modal() and host.fact("messages") == count and host.exists("email_title"),
        "A queued request published under the modal")
    host.dismiss()
    host.activate(mission)
    flush()
    assert(host.exists("mission_title") and not host.exists("email_title"),
        "The mission did not replace the mail reader")
    assert(host.fact("messages") == count - (local_first and 1 or 0),
        "The reader deletion did not respect the request order")
    assert(not host.modal() and host.diagnostic() == "")
end

local function after_input()
    host.point_at("hud_sendmail")
end

local function on_tick()
    host.tick(1)
end

function check.request_order()
    assert(host.diagnostic() == "")
    competing_requests(false, after_input)
end

function check.request_order_replaced()
    assert(host.diagnostic() == "")
    competing_requests(true, on_tick)
end

function check.request_order_invalid()
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Invalid Desktop request order"), diagnostic)
    competing_requests(false, on_tick)
end

function check.pane_route_reload()
    local function replace(destination, result)
        host.write_lua_source("layout", ([[
return {
    open = function() return "desktop" end,
    compose = function() return %q end,
    handle = function(state, action)
        if action == "hacker-elite:status-pane" then
            host.command("show", %q)
        elseif action == "close" then
            host.command("close", "")
        end
        return state
    end
}
]]):format(result, destination))
        host.key("Shift+Alt+F5", false)
        return host.diagnostic()
    end

    click("hud_status")
    local status = host.control("status_title")
    local accepted = replace("hacker-elite:hardware-pane", "form")
    assert(accepted == "" and not host.modal(), accepted)
    assert(host.control("status_title") == status, "Reload replaced the open pane")
    click("status_title")
    click("hud_status")
    assert(host.exists("hw_title") and not host.exists("status_title"))
    local hardware = host.control("hw_title")

    local rejected = replace("hacker-elite:memory-pane", "invalid")
    assert(host.modal() and host.contains(rejected, "Invalid desktop pane route"), rejected)
    assert(host.control("hw_title") == hardware, "Rejection changed the open pane")
    host.dismiss()
    click("hw_title")
    click("hud_status")
    assert(host.exists("hw_title") and not host.exists("memory_title"), "Rejection replaced the accepted route")
    hardware = host.control("hw_title")

    host.write_lua_source("choose_report", [[
local function empty() return "" end
local function handle(pane)
    return pane == "hacker-elite:hardware-pane" and "pane-route-development:report" or pane
end
return {open = empty, compose = empty, handle = handle}
]])
    host.write_lua_source("report", [[
return {
    open = function() return "report" end,
    compose = function(state)
        host.text("report_title", "pane-route-development:" .. state, "title", 700, 180, 180, 25, "", "")
        host.text("report_details", "pane-route-development:details", "button", 700, 210, 180, 24, "details", "")
        return "form"
    end,
    handle = function(state, action)
        return action == "details" and "details" or state
    end
}
]])
    host.select_manifest("pane-route-development", "registered")
    accepted = replace("hacker-elite:hardware-pane", "form")
    assert(accepted == "" and not host.modal() and host.control("hw_title") == hardware, accepted)
    click("hw_title")
    click("hud_status")
    assert(host.caption("report_title") == "Operator report" and not host.exists("hw_title"))

    local report = host.control("report_title")
    host.select_manifest("pane-route-development", "original")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control("report_title") == report)
    click("report_details")
    assert(host.caption("report_title") == "Report details", "The open pane lost its accepted pack")
    click("hud_status")
    click("hud_status")
    assert(host.exists("hw_title") and not host.exists("report_title"))
end

function check.reader_route_reload()
    click(message)
    host.tick(1000)
    local subject, reader = host.caption("email_subject"), host.control("email_title")
    local count = host.fact("messages")

    host.write_lua_source("select_reader", [[
local function empty() return "" end
local function handle(kind)
    return kind == "message" and "pane.review" or "pane.missing"
end
return {open = empty, compose = empty, handle = handle}
]])
    host.write_lua_source("entry", [[
local routes = {
    ["desktop.panes"] = "hacker-elite:desktop-panes",
    ["pane.review"] = "reader-route-development:reader",
}
return {
    open = function(operation) return routes[operation] or "" end,
    compose = function() return "none" end,
    handle = function(_, kind, key) return kind == "action" and key or "" end,
}
]])
    host.write_lua_source("reader", [[
return {
    open = function() host.named_fields(); return "reading" end,
    compose = function()
        host.string_arg("value", host.field_text("subject"))
        host.text("review_subject", host.format("hacker-elite:desktop.mail.subject"),
                  "button", 728, 190, 289, 24, "close", "")
        return "form"
    end,
    handle = function(state, action, current)
        assert(current)
        if action == "close" then host.command("close", "") end
        return state
    end,
}
]])
    host.select_manifest("reader-route-development", "registered")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control("email_title") == reader, host.diagnostic())
    click("email_close")
    click(message)
    assert(host.exists("review_subject") and host.caption("review_subject") == subject, host.diagnostic())
    local review = host.control("review_subject")

    click(mission)
    assert(host.modal() and host.contains(host.diagnostic(), "requested view is no longer registered"), host.diagnostic())
    assert(host.control("review_subject") == review and host.fact("messages") == count)
    host.dismiss()

    host.select_manifest("reader-route-development", "original")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control("review_subject") == review, host.diagnostic())
    click("review_subject")
    assert(not host.exists("review_subject") and not host.modal(), host.diagnostic())
    click(message)
    assert(host.exists("email_title") and host.fact("messages") == count)
end

function check.overlay_route_reload()
    local stock_launcher, custom_launcher = "hud_swmenu 1", "edited_launcher_close"
    local custom_gateway = "edited_gateway_close"
    local map = host.control(small)
    local function reload(launcher)
        host.write_lua_source("select_overlay", ([[
local function empty() return "" end
local function handle(destination)
    if destination == "hacker-elite:software-launcher" then return "overlay-route-development:" .. %q end
    if destination == "hacker-elite:gateway-layout" then return "overlay-route-development:gateway" end
    return destination
end
return {open = empty, compose = empty, handle = handle}
]]):format(launcher))
        host.key("Shift+Alt+F5", false)
        assert(not host.modal() and host.diagnostic() == "", host.diagnostic())
    end

    click("hud_software")
    local launcher = host.control(stock_launcher)
    host.write_lua_source("launcher", [[
return {
    open = function() return "menu" end,
    compose = function(state, count)
        assert(count > 0)
        host.menu(1)
        host.row("edited_launcher_close", "hacker-elite:desktop.software.category.files", "",
                 3, 678, 100, 15, 678, 0, "", "dismiss", false, 255)
        return state
    end,
    handle = function(state, _, action) return action == "dismiss" and "close" or state end,
}
]])
    host.write_lua_source("gateway", [[
return {
    open = function() return "gateway" end,
    compose = function()
        assert(host.cpu(1) > 0)
        host.text("edited_gateway_close", "hacker-elite:gateway.layout.title", "button",
                  25, 55, 100, 30, "close", "")
        return "form"
    end,
    handle = function(state, action)
        if action == "close" then host.command("close", "") end
        return state
    end,
}
]])
    host.select_manifest("overlay-route-development", "registered")
    reload("launcher")
    assert(host.control(stock_launcher) == launcher and not host.exists(custom_launcher))
    click("hud_software")
    click("hud_software")
    assert(host.exists(custom_launcher) and not host.exists(stock_launcher), host.diagnostic())
    click(custom_launcher)
    assert(not host.exists(custom_launcher) and not host.modal(), host.diagnostic())

    click("hud_hardware")
    click("hw_showgateway")
    local gateway = host.control(custom_gateway)
    assert(not host.exists("gateway_close") and not host.exists(small))
    reload("gateway")
    click("hud_software")
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "not registered for this snapshot"), diagnostic)
    assert(host.control(custom_gateway) == gateway and not host.exists(custom_launcher))
    host.dismiss()

    host.select_manifest("overlay-route-development", "original")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control(custom_gateway) == gateway, host.diagnostic())
    click(custom_gateway)
    assert(not host.exists(custom_gateway) and host.control(small) == map, host.diagnostic())
    click("hud_software")
    assert(host.exists(stock_launcher) and not host.exists(custom_launcher))
end

function check.request_orders_reload()
    local function write_order(file, names)
        host.write_lua_source(file, 'return {order = function() return "' .. names .. '" end}')
    end
    local function reload_orders()
        host.key("Shift+Alt+F5", false)
        return host.diagnostic()
    end
    local tail = " links public-form raise-overlays"

    shell_order(false)
    click("email_close")
    write_order("layout", "remote view-errors local-after-layout shell bank-menu bank-account "
        .. "local-before-layout gateway-layout" .. tail)
    write_order("shell_requests", "logoff notifications lan-view connection-analysis toolbar compact-map expanded-map")
    local accepted = reload_orders()
    assert(accepted == "" and not host.modal(), accepted)
    shell_order(true)
    click("hud_sendmail")

    write_order("shell_requests", "logoff toolbar lan-view connection-analysis notifications compact-map expanded-map")
    write_order("layout", "shell shell")
    local rejected = reload_orders()
    assert(host.modal() and host.contains(rejected, "hacker-elite:desktop-requests"), rejected)
    host.dismiss()

    shell_order(true)
    click("hud_sendmail")
    competing_requests(true, on_tick)
end

function check.pane_phase_reordered()
    competing_requests(true, on_tick)
end

local function edit(button)
    click(button)
    host.interact("hover", body)
    host.text_input("draft")
    assert(host.caption(body) == "draft")
    return host.control(body)
end

local function map_stacking(map_first)
    local title, dialler = "status_title", "dialler.number"
    click("linksscreen_link " .. host.link("128.185.0.4"))
    local number = host.control(dialler)
    click("hud_hardware")
    local pane, compact = host.control(title), host.control(small)
    local before = host.record()
    click(small)
    local expanded = host.control(large)
    assert(host.control(title) == pane and host.control(dialler) == number and host.record() == before)
    assert(host.hit_target(dialler) == (map_first and large or dialler), "Dialler hit priority followed the wrong stack")
    click(title)
    assert(host.exists(title) == map_first, "The wrong control received the click at the pane's title")

    if map_first then
        click("hud_software")
        assert(host.exists("hud_swmenu 1"), "Could not open the launcher: " .. host.diagnostic())
    end
    click("worldmap_close")
    assert(host.control(small) == compact and host.control(dialler) == number and host.record() == before)
    if map_first then
        click(small)
        assert(host.control(large) == expanded and host.control(title) == pane and host.control(dialler) == number)
        assert(host.hit_target(title) == large and host.hit_target(dialler) == large)
        click("worldmap_close")
        assert(host.control(small) == compact and host.control(dialler) == number)
        click(title)
        assert(not host.exists(title))
    end
    assert(host.record() == before and not host.modal())
end

local function select_map_forms(compact, expanded)
    host.write_lua_source("select_map", ([[
local function empty() return "" end
local function handle(kind, connection)
    assert(connection == "disconnected")
    return kind == "compact" and %q or %q
end
return {open = empty, compose = empty, handle = handle}
]]):format(compact or "hacker-elite:compact-map", expanded or "hacker-elite:expanded-map"))
end

function check.map_form_reload()
    local custom_close, slider = "edited_map_close", "worldmap_zoom"
    local original, record = host.control(small), host.record()
    host.write_lua_source("expanded", [[
local base = (...).base_map
local function compose(state, kind, defcon, first, ...)
    local result = base.compose(state, kind, defcon, first, ...)
    if type(kind) == "number" and first == nil then
        host.text("edited_map_close", "hacker-elite:map.expanded.close.tooltip", "centered-clipped-button",
                  650, 574, 160, 15, "close", "hacker-elite:map.expanded.close.tooltip")
    end
    return result
end
return {open = base.open, compose = compose, handle = base.handle}
]])
    select_map_forms(nil, "map-form-development:expanded")
    host.select_manifest("map-form-development", "registered")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control(small) == original, host.diagnostic())
    click(small)
    assert(host.exists(custom_close), host.diagnostic())

    local function zoom_indicator()
        local x, y = host.bounds(slider, "x"), host.bounds(slider, "y")
        for offset = 0, host.bounds(slider, "w") - 1 do
            if host.rgb(x + offset, y) == 0x0000b2 then return offset end
        end
        error("Missing zoom indicator")
    end
    local initial_zoom = zoom_indicator()
    click("worldmap_zoomin")
    local zoomed = zoom_indicator()
    assert(initial_zoom ~= zoomed, "Zoom did not move the indicator")
    local current = host.control(large)
    select_map_forms(nil, "hacker-elite:compact-map")
    host.key("F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "not registered for this snapshot"), diagnostic)
    assert(host.control(large) == current and zoom_indicator() == zoomed and host.exists(custom_close))
    host.dismiss()

    host.select_manifest("map-form-development", "original")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.control(large) == current and zoom_indicator() == zoomed, host.diagnostic())
    click("worldmap_zoomout")
    assert(zoom_indicator() == initial_zoom and not host.modal(), host.diagnostic())
    click("worldmap_zoomin")
    assert(zoom_indicator() == zoomed)

    host.key("F5", false)
    assert(not host.modal() and not host.exists(custom_close) and zoom_indicator() == zoomed, host.diagnostic())
    assert(host.control(large) ~= current and host.record() == record)
    click("worldmap_close")
    assert(host.control(small) == original)
end

function check.compact_map_form_reload()
    local expand = "edited_compact_expand"
    local original, record = host.control(small), host.record()
    host.write_lua_source("compact", [[
local base = (...).base_compact
local function compose(state, part, ...)
    local result = base.compose(state, part, ...)
    if type(part) == "number" then
        host.region("edited_compact_expand", 975, 174, 22, 16, "expand", "hacker-elite:map.compact.tooltip")
    end
    return result
end
return {open = base.open, compose = compose, handle = base.handle}
]])
    select_map_forms("map-form-development:compact")
    host.select_manifest("map-form-development", "compact")
    host.key("Ctrl+F5", false)
    assert(host.exists(expand) and not host.modal() and host.control(small) ~= original, host.diagnostic())
    local replacement = host.control(expand)

    select_map_forms("hacker-elite:expanded-map")
    host.key("Ctrl+F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "not registered for this snapshot"), diagnostic)
    assert(host.control(expand) == replacement)
    host.dismiss()

    click(expand)
    assert(host.exists(large) and not host.exists(expand), host.diagnostic())
    host.select_manifest("map-form-development", "original")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal() and host.exists(large), host.diagnostic())
    click("worldmap_close")
    assert(host.control(expand) == replacement and not host.exists(large))
    click(expand)
    assert(host.exists(large) and not host.modal(), host.diagnostic())
    click("worldmap_close")

    host.key("Ctrl+F5", false)
    assert(not host.modal() and not host.exists(expand) and host.exists(small), host.diagnostic())
    assert(host.record() == record)
end

function check.map_request_reload()
    click(small)
    local expanded = host.control(large)
    local function reload(body)
        host.write_lua_source("layout", "return {handle = function(source, overlay) " .. body .. " end}")
        host.key("Shift+Alt+F5", false)
    end

    reload('return source == "compact" and overlay == "compact" and "deliver" or ""')
    assert(not host.modal() and host.diagnostic() == "")
    click("worldmap_close")
    assert(host.control(large) == expanded and not host.exists(small))

    reload('if overlay == "layout" then return "wrong" end; return source == overlay and "deliver" or ""')
    assert(host.modal() and host.contains(host.diagnostic(), "hacker-elite:desktop-map-requests"))
    host.dismiss()
    click("worldmap_close")
    assert(host.control(large) == expanded and not host.exists(small))

    reload('return source == overlay and "deliver" or ""')
    assert(not host.modal() and host.diagnostic() == "")
    assert(host.control(large) == expanded and not host.exists(small), "Reload replayed a declined click")
    click("worldmap_close")
    assert(host.exists(small) and not host.exists(large))
end

function check.stale_map_request()
    click("hud_hardware")
    host.activate(small)
    host.activate("hw_showgateway")
    host.tick(1)
    assert(host.exists("gateway_background") and not host.exists(small) and not host.exists(large))
    click("gateway_close")
    assert(host.exists(small) and not host.exists(large), "The old compact request outlived its overlay")
    click(small)
    assert(host.exists(large) and not host.exists(small))
end

function check.map_stack_default()
    map_stacking(false)
end

function check.map_stack_replaced()
    map_stacking(true)
end

function check.map_stack_events_reload()
    local dialler = "dialler.number"
    click("linksscreen_link " .. host.link("128.185.0.4"))
    local number, compact = host.control(dialler), host.control(small)
    local record = host.record()
    click(small)
    local expanded = host.control(large)
    assert(host.hit_target(dialler) == large, "Stock policy did not apply the expanded phase")
    click("worldmap_close")

    host.write_lua_source("layout", [[
return {order = function(event, launcher, layout, expanded, changed)
    if event == "gateway" or event == "tasks" then return event end
    if event == "launcher-requests" then return launcher and "launcher-requests" or "" end
    if event == "navigation" then return changed and not layout and "navigation compact" or "navigation" end
    return changed and launcher and not layout and "compact" or ""
end}
]])
    host.key("Shift+Alt+F5", false)
    assert(host.diagnostic() == "" and not host.modal())
    click(small)
    assert(host.control(large) == expanded and host.control(dialler) == number)
    assert(host.hit_target(dialler) == dialler, "Reload did not change the phase used for map navigation")
    click("worldmap_close")

    host.write_lua_source("layout", [[
return {order = function(_, _, layout, expanded, changed)
    if layout and expanded and changed then return "navigation navigation" end
    return ""
end}
]])
    host.key("Shift+Alt+F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "hacker-elite:desktop-overlay-events"), diagnostic)
    host.dismiss()
    assert(host.control(small) == compact)
    click(small)
    assert(host.control(large) == expanded and host.control(dialler) == number and host.record() == record)
    assert(host.hit_target(dialler) == dialler, "Rejected policy displaced the active map phase")
end

function check.overlays()
    edit("hud_sendmail")
    click(small)
    assert(host.exists(large))
    closed(body)
    click("worldmap_close")
    assert(host.exists(small))
    closed(large)
    click("hud_sendmail")
    assert(host.caption(body) == "draft")
    click("hud_hardware")
    click("hw_showgateway")
    assert(host.exists("gateway_background") and not host.exists(small))
    closed("hw_title")
    click("hud_status")
    local status = host.control("status_title")
    click("gateway_close")
    assert(host.control("status_title") == status and host.exists(small))
    closed("gateway_background")
    assert(host.record() == host.roundtrip())
end

function check.redirect()
    click("hud_hardware")
    local status = host.control("status_title")
    assert(not host.exists("hw_title"))
    click("hud_hardware")
    assert(host.control("status_title") == status)
    click("hud_status")
    closed("status_title")
    click(message)
    assert(host.exists("memory_title") and not host.exists("email_title"))
end

function check.keep()
    local editor = edit("hud_memory")
    click(small)
    assert(host.exists(large) and host.control(body) == editor)
    click("sendmail_tto")
    assert(host.exists("sendmail_addressbook 0"))
    click("sendmail_tto")
    click("worldmap_close")
    assert(host.exists(small) and host.control(body) == editor)
    click(mission)
    assert(host.exists("gateway_background") and host.control(body) == editor)
    click("gateway_close")
    assert(host.control(body) == editor)
    host.interact("hover", "sendmail_subject")
    host.key("Tab", false)
    host.text_input(" continued")
    assert(host.caption(body) == "draft continued")
end

local function reject(button, target, conflict, expected)
    local editor = edit(button)
    local original, world = host.control(small), host.record()
    if conflict then host.reserve(conflict) end
    local foreign = conflict and host.control(conflict)
    click(target)
    local diagnostic = host.diagnostic()
    assert(host.modal() and diagnostic ~= "" and host.sounds("sounds/close.wav", 25) == 0)
    if expected then assert(host.contains(diagnostic, expected), diagnostic) end
    assert(host.control(body) == editor and host.caption(body) == "draft" and host.control(small) == original)
    assert(host.record() == world)
    if conflict then assert(host.control(conflict) == foreign) end
    host.dismiss()
    host.tick(1)
    assert(not host.modal() and host.control(body) == editor)
    host.interact("hover", "sendmail_subject")
    host.key("Tab", false)
    host.text_input(" intact")
    assert(host.caption(body) == "draft intact")
end

function check.failed_map() reject("hud_sendmail", small, large) end
function check.invalid_map_form()
    reject("hud_sendmail", small, nil, "not registered for this snapshot")
    assert(not host.exists(large))
end
function check.failed_pane() reject("hud_sendmail", "hud_hardware", "hw_title") end
function check.pane_phase_invalid()
    reject("hud_sendmail", "hud_hardware", nil, "Invalid desktop pane command phase")
end
function check.pane_retention()
    host.set("speed", 0)
    local world, disk = host.record(), host.disk()
    reject("hud_sendmail", "hud_hardware", nil, "Invalid Desktop pane retention")

    click("hud_status")
    assert(host.exists("status_title") and not host.exists(body))
    assert(host.record() == world and host.disk() == disk)
    click("hud_sendmail")
    assert(host.exists(body) and not host.contains(host.caption(body), "draft"))
end
function check.invalid_reply() reject("hud_memory", "hud_finance") end
function check.missing_upgrade() reject("hud_memory", "hud_software") end
function check.invalid_form()
    reject("hud_sendmail", "hud_hardware", nil, "local form is not registered")
    click("hud_sendmail")
    closed(body)
    click("hud_sendmail")
    assert(host.caption(body) == "draft intact")
end

function check.collection_forms()
    local world = host.record()
    click("hud_finance")
    assert(host.exists("memory_block 0") and not host.exists("finance_title"))
    click("hud_memory")
    assert(host.exists("finance_account 0") and not host.exists("memory_title"))
    host.tick(1)
    assert(host.exists("finance_balance") and not host.modal())
    click("hud_memory")
    closed("finance_title")
    click("hud_finance")
    assert(host.exists("memory_title") and host.record() == world)
end

function check.inspection_form()
    local editor = edit("hud_sendmail")
    click("hud_status")
    assert(not host.exists("status_title") and host.exists("hw_title"))
    assert(not host.exists(body) and not host.modal())
    host.activate_retired(editor)
    host.tick(1000)
    assert(host.exists("hw_title") and not host.exists(body))
    click("hud_status")
    closed("hw_title")
    click("hud_sendmail")
    assert(host.caption(body) == "draft")
end

function check.editor_route()
    local editor = edit("hud_status")
    click("hud_hardware")
    assert(host.modal() and host.contains(host.diagnostic(), "requires the purchased HUD upgrade"))
    assert(host.control(body) == editor and host.caption(body) == "draft")
    assert(not host.exists("analysis_close"))
    host.dismiss()
    host.tick(1)

    click("hud_status")
    closed(body)
    click(message)
    local reader = host.control("email_title")
    local world = host.record()
    click("email_reply")
    assert(host.modal() and host.contains(host.diagnostic(), "requires a local mail composer"))
    assert(host.control("email_title") == reader and not host.exists(body))
    assert(host.record() == world)
    host.dismiss()
end

function check.invalid_overlay()
    local editor = edit("hud_memory")
    click(small)
    local map, world = host.control(large), host.record()
    assert(host.control(body) == editor)
    host.sounds("sounds/close.wav", -1)
    for _, control in ipairs({ "hud_software", mission }) do
        click(control)
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, "not registered for this snapshot"), diagnostic)
        assert(host.control(body) == editor and host.caption(body) == "draft" and host.control(large) == map)
        assert(not host.exists("hud_swmenu 1") and not host.exists("gateway_background"))
        assert(host.sounds("sounds/close.wav", 25) == 0 and host.record() == world)
        host.dismiss()
    end
    click("worldmap_close")
    assert(host.exists(small) and host.control(body) == editor and not host.modal())
    click(mission)
    assert(host.exists("gateway_background") and host.control(body) == editor and host.caption(body) == "draft")
end

function check.pack_form()
    edit("hud_sendmail")
    local page = host.control(small)
    click("hud_hardware")
    assert(host.control(small) == page and not host.exists(body))
    local close = host.control("local_close")
    assert(host.caption("local_title") == "Local summary")

    click("local_invalid")
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Invalid local form command"), diagnostic)
    assert(host.control("local_close") == close and host.caption("local_title") == "Local summary")
    host.dismiss()

    click("local_details")
    assert(host.caption("local_title") == "Local details")
    host.activate_retired(close)
    host.point_at("local_title")
    assert(host.exists("local_close") and not host.modal())
    click("local_back")
    assert(not host.exists(large) and host.caption("local_title") == "Local summary",
        "Recomposition placed the active pane behind the map")
    click("local_details")

    local loaded_close = host.control("local_close")
    host.manifest("unregistered")
    host.key("F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "desktop form is not registered"), diagnostic)
    assert(host.control("local_close") == loaded_close and host.caption("local_title") == "Local details")
    host.dismiss()

    host.manifest("edited")
    host.key("F5", false)
    assert(host.bounds("local_title", "x") == 720 and host.caption("local_title") == "Local summary")
    assert(host.control(small) == page and not host.modal())
    host.activate_retired(loaded_close)
    host.point_at("local_title")
    assert(host.exists("local_close"))
    click("local_close")
    assert(not host.exists("local_close") and host.control(small) == page and not host.modal())
    click("hud_sendmail")
    assert(host.caption(body) == "draft")
end

local function run(name)
    local disk = host.disk()
    assert(host.same_gameplay())
    click("okbutton 0 0 127.0.0.1")
    host.tick(1000)
    host.set("speed", 0)
    host.sounds("sounds/close.wav", -1)
    check[name]()
    host.advance(1)
    assert(host.disk() == disk and host.diagnostic() == "")
    return nil
end

return { cases = cases, run = run }
