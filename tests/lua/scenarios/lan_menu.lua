-- SPDX-License-Identifier: GPL-3.0-or-later
local relay = "10.20.30.40"
local finish = "highsecurity_proceed"

local function services_for(address)
    local services = {
        {name = "files", page = 4, label = "File Server", operation = "files.list", log = "Accessed fileserver"},
        {name = "logs", page = 5, label = "Log Server", operation = "logs.read"},
        {name = "console", page = 6, label = "Console", operation = "console.open", log = "Accessed console"},
    }
    for i, service in ipairs(services) do
        local suffix = (i - 1) .. " " .. service.page .. " " .. address
        service.row = "menuscreentext " .. suffix
        service.icon = "menuscreenimage " .. suffix
    end
    return services
end

local function cases()
    for _, name in ipairs({"files", "logs", "console", "limited", "retry", "disconnect", "reload"}) do
        local reload = name == "reload" or name == "logs" or name == "files" or name == "console"
        host.scenario(name, "en", "", "", reload and "shortcuts" or "", 12345, false)
    end
    host.scenario("reload-exit", "en", "", "", "shortcuts", 12345, false)
    host.scenario("reload-page-handoff", "en", "", "", "shortcuts", 12345, false)
    host.scenario("reload-page-visibility", "en", "", "", "shortcuts", 12345, false)
    host.scenario("update-priority", "en", "lan-update-priority", "", "", 12345, false)
    host.scenario("invalid-priority", "en", "lan-invalid-priority", "", "", 12345, false)
    host.scenario("lan-view-default", "en", "", "", "", 12345, false)
    host.scenario("lan-view-alias", "en", "lan-view-alias", "", "", 12345, false)
    host.scenario("lan-view-alias-unowned", "en", "lan-view-alias", "", "", 12345, false)
    host.scenario("lan-view-routing", "en", "lan-view-routing", "lan-view-disconnect-first", "", 12345, false)
    host.scenario("lan-view-open-only", "en", "lan-view-open-only", "", "", 12345, false)
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function dial(level, repeat_open, unowned)
    local address = host.mainframe(level)
    host.lan_main_server(address)
    host.set("speed", 1)
    host.save()
    host.reopen()
    host.plan_route(relay, address)
    click("worldmap_smallmap")
    click("worldmap_connect")
    for _ = 1, 50 do
        if host.fact("lanNode") == 3 then break end
        host.tick(110)
    end
    assert(host.destination() == address and host.fact("lanNode") == 3, host.diagnostic())
    if unowned then
        assert(not host.exists("hud_lanview") and not host.exists("lan_scale"),
            "Router entry offered LAN View without its selected upgrade")
        return address
    end
    click("hud_lanview")
    if repeat_open then
        click("hud_lanview")
        assert(host.bounds("lan_scale", "w") > 0, "An explicit open closed the active LAN View")
    end
    click("lansystem 7")
    click("lansystem 15")
    click("lan_connect")
    assert(host.fact("lanNode") == 15, host.diagnostic())
    click("lan_main_server_ok")
    assert(host.exists(finish) and host.principal() == "", host.diagnostic())
    return address
end

local function login(level, retry)
    if retry then
        local prior, before, epoch = host.control(finish), host.record(), host.fact("access")
        host.reserve("menuscreen_subtitle")
        click(finish)
        assert(host.modal() and host.control(finish) == prior and host.principal() == "")
        assert(host.record() == before and host.fact("access") == epoch)
        host.dismiss()
        host.release("menuscreen_subtitle")
    end
    click(finish)
    assert(host.principal() == "Valid" and host.fact("security") == level, host.diagnostic())
    assert(host.fact("highSecurityHacks") == 1 and not host.exists(finish))
    assert(host.challenge_level(0) == 10 and host.challenge_level(1) == 10)
    assert(host.caption("menuscreen_subtitle") == "Main Menu")
end

local function guest(connection, services)
    assert(host.fact("lanNode") == 18 and host.fact("lanConnection") == connection)
    assert(not host.has_identity())
    for _, service in ipairs(services) do assert(not host.permitted(service.operation)) end
end

local function hop(connection, services)
    local files, icon = services[1].row, services[1].icon
    local row_id, icon_id = host.control(files), host.control(icon)
    click("hud_lanview")
    click("lansystem 18")
    click("lan_connect")
    click("lan_title")
    guest(connection, services)
    host.set("speed", 0)
    host.tick(1200)
    assert(host.control(files) == row_id and host.control(icon) == icon_id)
    assert(host.bounds(files, "x") == 140 and host.bounds(icon, "x") == 100)
    assert(host.ink(140, host.bounds(files, "y"), host.bounds(files, "w"), host.bounds(files, "h"), 180) > 0)
end

local function disabled(services, first)
    local menu, before = host.control("menuscreen_subtitle"), host.record()
    for i = first, #services do
        local row = services[i].row
        assert(host.bounds(row, "x") == 140)
        click(row)
        assert(host.control("menuscreen_subtitle") == menu and not host.modal())
    end
    assert(host.record() == before and host.diagnostic() == "")
end

local function visit(address, services, service, connection, name)
    local expected = host.log_snapshot(address)
    if service.log then expected = host.with_log(relay, "PLAYER", 1, service.log) end
    if name == "reload" then host.key("Space", false) else click(service.row) end
    for _ = 1, 10 do host.tick(200) end
    guest(connection, services)
    assert(host.log_snapshot(address) == expected, service.name)
    if service.name == "files" or service.name == "logs" then
        local files = service.name == "files"
        local close = files and "fileserverscreen_click 3 " .. address or "logscreen_close"
        local title = files and "fileserverscreen_maintitle" or "logscreen_maintitle"
        assert(host.caption(title) == (files and "Main Server" or "Log Server"))
        if name == service.name then
            local initial = host.control(close)
            host.key("F5", false)
            assert(host.control(close) ~= initial and host.log_snapshot(address) == expected, host.diagnostic())
            host.key("Escape", false)
            assert(host.exists(close))
            guest(connection, services)
        end
        click(close)
    else
        assert(host.caption("console_text 20") == "User 'Guest' logged on")
        local field = host.control("console_typehere")
        click("console_typehere")
        host.text_input("ex")
        host.key("F5", false)
        assert(host.control("console_typehere") ~= field and host.log_snapshot(address) == expected, host.diagnostic())
        guest(connection, services)
        host.text_input("it")
        assert(host.caption("console_typehere") == "/:>exit")
        host.key("Return", false)
        for _ = 1, 10 do host.tick(1001) end
    end
    host.tick(1200)
    assert(not host.exists("fileserverscreen_maintitle") and not host.exists("logscreen_close"))
    assert(not host.exists("console_typehere") and host.caption("menuscreen_subtitle") == "Main Menu")
    disabled(services, 1)
    guest(connection, services)
    if service.name == "console" then assert(host.log_snapshot(address) == expected) end
end

local function replace(files)
    local original = host.control(files)
    host.manifest("routing")
    host.key("F5", false)
    local accepted = host.control(files)
    assert(accepted ~= original)
    host.manifest("invalid")
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
    assert(host.control(files) == accepted and not host.exists("partial"))
    host.dismiss()
    host.manifest("original")

    click("hud_lanview")
    click("lan_scale")
    host.tick(500)
    local before = host.record()
    local detail = host.caption("lan_node_detail")
    assert(#detail > 0 and host.caption("lan_node_preview") == "Main Server")
    host.mouse("lan_scale", true)
    host.key("F5", false)
    host.mouse("lan_scale", false)
    assert(not host.modal() and host.control(files) == accepted, host.diagnostic())
    assert(host.caption("lan_node_detail") == detail and host.bounds("lan_title", "w") > 0)
    assert(host.caption("lan_scale") == "Fit map" and host.bounds("lan_pan_down", "w") > 0)
    click("lan_scale")
    click("lan_title")
    assert(host.control(files) == accepted and host.bounds("lan_scale", "w") == 0)
    assert(host.fact("lanNode") == 15 and host.permitted("files.list") and host.record() == before)
end

local function reload_page_handoff()
    host.set("speed", 0)
    local before = host.record()
    local page = host.control(finish)
    click("hud_lanview")
    assert(host.bounds("lan_scale", "w") > 0)

    local path = host.fact("lanPathSize")
    host.manifest("invalid-close")
    host.key("F5", false)
    assert(not host.modal(), host.diagnostic())
    click("lan_title")
    host.tick(1)
    local close_error = host.diagnostic()
    assert(host.modal() and host.contains(close_error, "LAN view action failed"), close_error)
    host.dismiss()
    assert(host.bounds("lan_scale", "w") > 0 and host.control(finish) == page)
    assert(host.fact("lanPathSize") == path and host.record() == before)

    host.manifest("invalid-opening")
    host.key("F5", false)
    assert(not host.modal(), host.diagnostic())
    click("lan_title")
    click("hud_lanview")
    assert(host.contains(host.diagnostic(), "Rejected retained map opening"))
    assert(host.bounds("lan_scale", "w") == 0 and host.control(finish) == page)
    assert(host.fact("lanPathSize") == path and host.record() == before)
    host.manifest("original")
    host.key("F5", false)
    click("hud_lanview")
    assert(not host.modal() and host.bounds("lan_scale", "w") > 0 and host.control(finish) == page, host.diagnostic())

    host.manifest("invalid-overlay")
    host.key("F5", false)
    local overlay_error = host.diagnostic()
    assert(host.modal() and host.contains(overlay_error, "Rejected LAN preview"),
        "F5 did not reload the open LAN overlay: " .. overlay_error)
    host.dismiss()
    assert(host.control(finish) == page and host.bounds("lan_scale", "w") > 0)

    host.mouse("worldmap_smallmap", true)
    host.key("F5", false)
    assert(not host.modal() and host.control(finish) == page, host.diagnostic())
    host.mouse("worldmap_smallmap", false)
    assert(host.exists("worldmap_close"), host.diagnostic())
    host.key("F5", false)
    assert(not host.modal() and host.control(finish) == page, host.diagnostic())
    host.activate("worldmap_close")
    host.tick(1)
    assert(not host.exists("worldmap_close"), "Expanded map did not close")
    assert(host.bounds("lan_scale", "w") > 0, "Closing the map hid the LAN overlay")

    click("lan_title")
    assert(host.bounds("lan_scale", "w") == 0)
    host.manifest("invalid-challenge")
    host.key("F5", false)
    local page_error = host.diagnostic()
    assert(host.modal() and host.contains(page_error, "Rejected challenge page"), page_error)
    assert(host.control(finish) == page)
    host.dismiss()

    host.manifest("original")
    host.key("F5", false)
    assert(not host.modal() and host.control(finish) ~= page and host.record() == before, host.diagnostic())

    click("hud_lanview")
    local covered_page = host.control(finish)
    local hit_before = host.hit_target(finish)
    host.manifest("page-first")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal(), host.diagnostic())
    host.key("F5", false)
    assert(not host.modal() and host.control(finish) ~= covered_page, host.diagnostic())
    assert(host.bounds("lan_scale", "w") > 0 and host.hit_target(finish) == hit_before,
        "Reloading the lower page changed its overlay's hit priority")
    assert(host.record() == before)

    local retained_map = host.control("lan_scale")
    local function reload_lower(previous)
        host.key("F5", false)
        assert(not host.modal() and host.control(finish) ~= previous, host.diagnostic())
        assert(host.control("lan_scale") == retained_map and host.hit_target(finish) == hit_before)
        assert(host.record() == before and host.fact("lanNode") == 15 and host.principal() == "")
    end

    host.manifest("page-alias")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal(), host.diagnostic())
    reload_lower(host.control(finish))
    local accepted = host.control(finish)
    host.manifest("page-conflict")
    host.key("Shift+Alt+F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Invalid or duplicate contextual reload registration"), diagnostic)
    host.dismiss()
    assert(host.control(finish) == accepted and host.control("lan_scale") == retained_map)
    reload_lower(accepted)
    host.manifest("original")
end

local function reload_page_visibility()
    host.set("speed", 0)
    click("hud_lanview")
    local overlay = host.control("lan_scale")
    local page = host.control(finish)
    click("worldmap_smallmap")
    local expanded = host.control("worldmap_largemap")
    local hit = host.hit_target(finish)
    local state = host.record()

    host.manifest("page-visible")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal(), host.diagnostic())
    host.mouse("worldmap_largemap", true)
    host.key("Ctrl+F5", false)
    assert(host.control(finish) == page)
    host.mouse("worldmap_largemap", false)
    host.key("Ctrl+F5", false)
    assert(not host.modal() and host.control(finish) ~= page, host.diagnostic())
    assert(host.control("lan_scale") == overlay and host.control("worldmap_largemap") == expanded)
    assert(host.hit_target(finish) == hit and host.record() == state)
    page = host.control(finish)

    host.key("Alt+F5", false)
    assert(not host.modal() and host.control(finish) == page, host.diagnostic())
    assert(host.control("lan_scale") == overlay and host.control("worldmap_largemap") == expanded)
    assert(host.hit_target(finish) == hit and host.record() == state)

    host.manifest("page-visible-invalid-overlay")
    host.key("Alt+F5", false)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Rejected LAN preview"), diagnostic)
    host.dismiss()
    assert(host.control(finish) == page and host.control("lan_scale") == overlay)
    assert(host.control("worldmap_largemap") == expanded and host.hit_target(finish) == hit and host.record() == state)

    host.manifest("page-visible-malformed")
    host.key("Shift+Alt+F5", false)
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Invalid page reload visibility result"), diagnostic)
    host.dismiss()
    host.manifest("page-visible")
    host.key("Ctrl+F5", false)
    assert(not host.modal() and host.control(finish) ~= page, host.diagnostic())
    assert(host.control("lan_scale") == overlay and host.control("worldmap_largemap") == expanded)
    assert(host.hit_target(finish) == hit and host.record() == state)
    host.manifest("original")
end

local function priority_handoff(address, services, connection, invalid)
    click(services[1].row)
    local close = "fileserverscreen_click 3 " .. address
    assert(host.exists(close))

    local date, header = host.fact("date"), host.caption("hud_date")
    host.set("speed", 1)
    host.clock(5000)
    host.tick(1)
    assert(host.fact("date") > date)
    local diagnostic = host.diagnostic()
    if invalid then
        assert(host.contains(diagnostic, "Invalid Desktop remote presentation priority"), diagnostic)
        assert(host.caption("hud_date") ~= header)
    else
        assert(diagnostic == "" and host.caption("hud_date") == header, diagnostic)
    end

    host.tick(1)
    assert(host.diagnostic() == "" and not host.modal())
    click(close)
    host.tick(1)
    assert(host.exists(services[1].row) and not host.exists(close))
    assert(host.caption("hud_date") ~= header and host.diagnostic() == "")
    guest(connection, services)
end

local function check_lan_view_routing(replaced)
    host.set("speed", 0)
    local auth = host.control(finish)
    local function map_is_open()
        return host.bounds("lan_scale", "w") > 0
    end
    assert(not map_is_open())

    host.activate("hud_lanview")
    assert(host.show_message("hacker-elite:login.retire.title", "hacker-elite:ui.retirement.unavailable.body"))
    host.tick(1)
    local diagnostic = host.diagnostic()
    assert(host.modal() and not map_is_open() and host.control(finish) == auth)
    if replaced then
        assert(host.contains(diagnostic, "A dialog blocks the LAN View request"), diagnostic)
    else
        assert(diagnostic == "", diagnostic)
    end
    host.dismiss()
    host.tick(1)
    assert(not map_is_open(), "A request blocked by a dialog was replayed")

    click("hud_lanview")
    assert(map_is_open() == not replaced, "The retained view did not follow the selected policy")
    assert(host.control(finish) == auth and host.principal() == "")
    if not replaced then
        click("hud_lanview")
        assert(not map_is_open())
        return
    end

    host.activate("hud_lanview")
    host.activate("worldmap_connect")
    host.tick(1)
    assert(host.fact("lanConnection") == 0 and not host.exists("lan_overlay"))
    diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, "Selected LAN View target is unavailable"), diagnostic)
end

local function check_open_only()
    host.set("speed", 0)
    local auth = host.control(finish)
    click("hud_lanview")
    click("lansystem 7")
    local inspection = host.caption("lan_node_preview")
    assert(inspection ~= "" and inspection ~= "Main Server", inspection)
    local inspected = host.record()

    click("hud_lanview")
    assert(host.bounds("lan_scale", "w") > 0)
    assert(host.caption("lan_node_preview") == inspection and host.record() == inspected,
        "Reopening a visible retained view reset its inspection or changed world state")
    assert(host.control(finish) == auth and host.principal() == "" and host.diagnostic() == "")
end

local function reload_exit(address, service)
    click(service.row)
    host.tick(1200)
    local close = "fileserverscreen_click 3 " .. address
    local control = host.control(close)
    local world = host.record()

    local function assert_stays()
        click(close)
        assert(host.control(close) == control and not host.exists("menuscreen_subtitle"), host.diagnostic())
        assert(host.record() == world)
    end

    host.manifest("stay-on-exit")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal(), host.diagnostic())
    assert_stays()

    host.manifest("invalid-exit")
    host.key("Shift+Alt+F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid Desktop remote exit route"), host.diagnostic())
    host.dismiss()
    assert_stays()

    host.manifest("original")
    host.key("Shift+Alt+F5", false)
    assert(not host.modal(), host.diagnostic())
    click(close)
    assert(not host.exists(close) and host.caption("menuscreen_subtitle") == "Main Menu", host.diagnostic())
end

local function run(name)
    local level = name == "limited" and 2 or 1
    local unowned = name == "lan-view-alias-unowned"
    local address = dial(level, name == "lan-view-open-only", unowned)
    if unowned then return nil end
    local connection = host.fact("lanConnection")
    local disk = host.disk()
    if name == "lan-view-default" or name == "lan-view-routing" or name == "lan-view-alias" then
        check_lan_view_routing(name == "lan-view-routing")
        assert(host.disk() == disk)
        return nil
    end
    if name == "lan-view-open-only" then
        check_open_only()
        assert(host.disk() == disk)
        return nil
    end
    if name == "reload-page-visibility" then
        reload_page_visibility()
        return nil
    end
    if name == "reload-page-handoff" then
        reload_page_handoff()
        assert(host.disk() == disk)
        return nil
    end
    login(level, name == "retry")
    local services = services_for(address)
    local selected = services[1]
    for i, service in ipairs(services) do
        assert(host.caption(service.row) == service.label)
        assert(host.permitted(service.operation) == (i == 1 or level == 1))
        if name == service.name then selected = service end
    end
    if name == "files" then
        assert(host.bounds(selected.row, "x") < 140 and host.bounds(selected.icon, "x") < 100)
    else
        host.tick(1200)
        if name == "logs" then host.capture("lan-entry-granted") end
    end
    if name == "reload" then replace(selected.row) end
    hop(connection, services)
    if name == "reload-exit" then
        reload_exit(address, selected)
        assert(host.disk() == disk)
        return nil
    end
    if name == "update-priority" or name == "invalid-priority" then
        priority_handoff(address, services, connection, name == "invalid-priority")
        assert(host.disk() == disk)
        return nil
    end
    if name == "reload" then
        local retained = host.control(selected.row)
        host.key("F5", false)
        assert(host.modal() and host.contains(host.diagnostic(), "stale view"))
        assert(host.control(selected.row) == retained)
        host.dismiss()
    end
    if name == "limited" then disabled(services, 2) end
    if name == "disconnect" then
        click("worldmap_connect")
        host.tick(1200)
        assert(host.fact("lanConnection") == 0 and not host.exists(selected.row))
    else
        if name == "files" then host.capture("lan-entry-retained") end
        visit(address, services, selected, connection, name)
        if name == "files" then host.capture("lan-entry-guest") end
        if name == "reload" then
            local prior = host.control(selected.row)
            host.key("F5", false)
            assert(host.control(selected.row) ~= prior)
            host.tick(1200)
            disabled(services, 1)
        end
    end
    assert(host.disk() == disk)
    return nil
end

return {cases = cases, run = run}
