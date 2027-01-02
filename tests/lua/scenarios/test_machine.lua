-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "128.185.0.4"
local start = "messagescreen_click 1 " .. address
local body = "messagescreen_message"
local close_error = "messagescreen_click 0 127.0.0.1"
local account, code = "useridscreen_name", "useridscreen_code"
local cue = "sounds/login.wav"
local replacement_cue = "sounds/fixture-login.wav"
local files = "menuscreentext 0 4 " .. address
local logs = "menuscreentext 1 3 " .. address
local close = "fileserverscreen_click 2 " .. address

local connections = {
    {name = "connection-bounced", running = true},
    {name = "connection-offline", running = false},
    {name = "connection-private", running = true},
    {name = "connection-preview", running = false, preview = "rejection"},
    {name = "connection-custom", running = false, pack = "org.example.authentication"},
    {name = "connection-error", running = true, pack = "connection-error"},
    {name = "connection-view-failure", running = false, pack = "connection-view-failure"},
}

local function cases(synthetic)
    local function add(name, pack, preview, locale)
        host.scenario(name, locale or "en", pack or "", "", preview or "", 12345, false)
    end
    add("default")
    add("custom", "org.example.authentication")
    add("fallback", "", "", "fr")
    add("stale")
    for _, site in ipairs(connections) do
        if synthetic or not site.preview then add(site.name, site.pack, site.preview) end
    end
    if synthetic then
        add("connection-direct", "signin")
        add("connection-cancel")
        add("welcome-reload", "", "greeting")
        add("userid-reload", "", "userid-reload")
        add("welcome-missing", "shop")
        add("form-failure")
        add("menu-reload", "", "shortcuts")
        add("menu-list-routes", "menu-list-routes", "shortcuts")
        host.scenario("menu-list-denied", "en", "org.example.authentication", "menu-list-routes",
                      "shortcuts", 12345, false)
    end
    for _, name in ipairs({"translated", "menu-failure", "permission-error", "welcome-failure",
                            "authentication-cue", "authentication-bad-cue"}) do add(name, name) end
    host.scenario("authentication-cue-view-failure", "en", "authentication-cue", "menu-failure", "", 12345, false)
    add("userid-files", "userid-files")
    add("userid-incompatible", "userid-incompatible")
    add("userid-options-files", "userid-options-files")
    add("userid-options-invalid", "userid-options-invalid")
    add("menu-child-files", "menu-child-files")
    add("menu-child-hide-console", "menu-child-hide-console")
    add("menu-child-rejected", "menu-child-rejected")
    add("menu-child-map-keep", "menu-child-map-keep")
    add("menu-child-map-invalid", "menu-child-map-invalid")
    add("menu-route-mismatch", "menu-route-mismatch")
    host.scenario("menu-route-choice", "en", "menu-route-choice", "menu-route-entry", "", 12345, false)
    host.scenario("userid-files-denied", "en", "userid-files", "userid-files-denied", "", 12345, false)
    for _, name in ipairs({"map", "malformed-code", "admin-code", "multiple-codes", "no-known-code"}) do add(name) end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function reload(manifest)
    host.manifest(manifest)
    key("F5")
end

local function reject(reason, id, control)
    local error = host.diagnostic()
    assert(host.contains(error, reason), error)
    assert(host.modal() and host.control(id) == control and not host.exists("partial"))
    click("msgbox_close")
end

local saved_code = {
    translated = "CODE:'rosebud'",
    ["admin-code"] = "CODE:'rosebud'",
    ["multiple-codes"] = "CODE:'rosebud'",
    ["malformed-code"] = "unparseable 'one' quote'",
}

local function dial(name)
    local bounced = name == "map" or name == "connection-bounced"
    if name == "menu-list-routes" or name == "menu-list-denied" then host.fixed_sites() end
    for _, site in ipairs(connections) do
        if site.name == name then host.private_site("128.185.0.8", address, site.running) end
    end
    host.set("speed", 1)
    if saved_code[name] then host.codes(address, saved_code[name]) end
    if name == "multiple-codes" then host.remember(address, "other-account", "wrong-code") end
    host.save()
    host.reopen()
    local disk = host.disk()
    click("okbutton 0 0 127.0.0.1")
    host.advance(1000)
    if bounced then
        click("worldmap_smallmap")
        host.advance(1000)
        click("worldmap 128.185.0.8")
        click("worldmap " .. address)
        click("worldmap_connect")
    else
        click("linksscreen_link " .. host.link(address))
    end
    assert(host.sound_events(cue) == "")
    if name == "connection-cancel" then
        assert(host.exists("dialler.number"))
        host.reopen()
        host.tick(3000)
        return disk
    end
    local previous, epoch
    if name == "connection-view-failure" then
        previous, epoch = host.control("linksscreen_link 0"), host.fact("access")
    end
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    assert(host.principal() == "")
    if previous then
        assert(host.control("linksscreen_link 0") == previous and host.fact("access") == epoch)
        assert(not host.has_security() and not host.exists("messagescreen_maintitle"))
    end
    if bounced then
        assert(host.hop(0) == "127.0.0.1" and host.hop(1) == "128.185.0.8")
        assert(host.hop(2) == address and host.hop(3) == "")
    end
    return disk
end

local function preview_rejection()
    host.set("speed", 0)
    local world = host.record()
    host.tick(500)
    local partial, old = host.caption(body), host.control(close_error)
    assert(partial ~= "" and host.caption("messagescreen_maintitle") == "Error 404")
    reload("invalid")
    reject("Rejected layout", close_error, old)
    assert(host.caption(body) == partial)

    reload("replacement")
    assert(host.exists("stay") and not host.exists(body))
    host.activate_retired(old)
    host.tick(1)
    click("stay")
    key("Return")
    assert(host.exists("stay") and host.record() == world)
    reload("original")
    local resumed = host.caption(body)
    assert(host.control(close_error) ~= old and host.contains(resumed, partial))
    host.tick(250)
    assert(host.caption(body) ~= resumed and host.contains(host.caption(body), resumed))
    assert(host.record() == world)
    host.set("speed", 1)
    key("Keypad Enter")
end

local function rejected_connection(name)
    local epoch = host.fact("access")
    assert(host.fact("connected") == 0 and host.hop(0) == "127.0.0.1" and host.hop(1) == "")
    assert(not host.has_security() and not host.modal() and host.sound_events(cue) == "")
    assert(host.caption(body) == "" and host.tooltip(close_error) == "OK")
    if name == "connection-preview" then
        preview_rejection()
    else
        local offline = name == "connection-offline"
        local title = offline and "Error 404" or "Failed to establish connection"
        local subtitle = offline and "System not found" or "External connections not permitted"
        assert(host.caption("messagescreen_maintitle") == title)
        assert(host.caption("messagescreen_subtitle") == subtitle)
        host.tick(2000)
        assert(host.caption(body) ~= "")
        host.capture(name)
        if offline then
            key("Return")
        else
            host.set("speed", 0)
            key("Return")
            assert(host.exists(close_error))
            click(close_error)
        end
    end
    assert(host.exists("linksscreen_link 0") and not host.exists(body))
    assert(host.fact("access") == epoch and not host.has_security() and host.principal() == "")
end

local function check_connection(name, disk)
    if name == "connection-error" or name == "connection-view-failure" then
        assert(host.fact("connected") == 0 and host.modal() and host.exists("linksscreen_link 0"))
        assert(not host.exists(body) and not host.exists(account) and host.sound_events(cue) == "")
        assert(host.diagnostic() ~= "")
    elseif name == "connection-cancel" then
        assert(host.fact("connected") == 0 and host.principal() == "" and not host.exists("dialler.number"))
        assert(not host.exists(body) and not host.exists(account) and host.sound_events(cue) == "")
    elseif name == "connection-offline" or name == "connection-private" or name == "connection-preview" then
        rejected_connection(name)
    else
        assert(host.destination() == address and host.exists(account) and not host.exists(body))
        assert(not host.modal() and host.caption(account) == "" and host.sound_events(cue) == "cache")
        if name ~= "connection-bounced" then
            assert(host.hop(0) == "127.0.0.1" and host.hop(1) == address and host.hop(2) == "")
        end
    end
    assert(host.disk() == disk and host.diagnostic() == "")
    return nil
end

local function check_background()
    local a, b = host.color("ButtonNormalA"), host.color("ButtonNormalB")
    local x, y = host.bounds(start, "x"), host.bounds(start, "y")
    for _, edge in ipairs({x + 2, x + host.bounds(start, "w") - 3}) do
        local pixel = host.rgb(edge, y + 2)
        for _, shift in ipairs({0, 8, 16}) do
            local low, high, value = (a >> shift) & 255, (b >> shift) & 255, (pixel >> shift) & 255
            assert(value >= math.min(low, high) and value <= math.max(low, high), "Clipped Start button")
        end
    end
end

local function welcome(name)
    assert(host.destination() == address and host.exists(start))
    host.tick(1000)
    local prefix = host.caption(body)
    assert(#prefix > 0)
    if name == "default" or name == "custom" or name == "fallback" then check_background() end
    if name == "no-known-code" then
        host.set("speed", 0)
        key("Return")
        assert(host.exists(account) and host.fact("speed") == 0)
        host.set("speed", 1)
    elseif name == "welcome-reload" then
        local world = host.record()
        reload("replacement")
        local skip = host.control("skip")
        assert(not host.exists(body))
        key("Return")
        assert(host.control("skip") == skip and not host.modal())
        click("skip")
        reject("Invalid remote view action", "skip", skip)
        assert(host.principal() == "")
        reload("invalid")
        reject("Rejected layout", "skip", skip)
        reload("wrong-sign-in")
        local wrong = host.control("skip")
        key("Space")
        reject("Invalid remote sign-in operation", "skip", wrong)
        assert(host.record() == world and host.principal() == "" and not host.exists(account))
        reload("routing")
        local routed = host.control("skip")
        assert(routed ~= skip)
        key("Escape")
        assert(host.control("skip") == routed)
        reload("bad-source")
        reject("cannot request a data source", "skip", routed)
        reload("bad-observation")
        reject("Unknown tutorial page observation", "skip", routed)
        assert(host.record() == world)
        key("Space")
    else
        local full = host.catalog("hacker-elite:remote.test.welcome.body")
        host.tick(999)
        assert(#host.caption(body) > #prefix and host.caption(body) ~= full)
        host.tick(1)
        assert(host.caption(body) == full)
        if name == "form-failure" then
            local original, world = host.control(start), host.record()
            host.graphic("userid.tif", false)
            click(start)
            host.graphic("userid.tif", true)
            assert(host.modal() and host.control(start) == original and host.exists(body))
            assert(host.destination() == address and host.principal() == "" and not host.exists(account))
            assert(host.record() == world)
            host.dismiss()
            host.diagnostic()
        end
        click(start)
    end
    assert(host.principal() == "" and not host.modal())
    assert(host.caption(account) == "" and host.caption(code) == "")
end

local function input(user, password)
    click(account)
    key("Escape")
    host.text_input(user)
    key("Tab")
    key("Escape")
    host.text_input(password)
end

local function custom_access(name)
    return name == "custom" or name == "menu-list-denied"
end

local function credentials(name, feedback)
    if name == "default" then
        local text = "a"
        for _ = 1, 6 do text = text .. text end
        input(text .. text, text)
        key("Return")
        assert(host.principal() == "" and #host.caption(account) == 127 and #host.caption(code) == 63)
    end
    input("agent", "scenario-private-key")
    key("Return")
    host.advance(1500)
    assert(host.principal() == "" and host.caption("useridscreen_message") ~= "")
    assert(not host.tracing() and host.sounds(feedback, -1) == 0)
    if name == "multiple-codes" then
        assert(not host.exists(code .. " 2"))
        click(code .. " 1")
        host.tick(5000)
        assert(host.principal() == "" and host.caption(account) == "other-account" and host.caption(code) == "wrong-code")
    end
    if saved_code[name] then
        click(code .. " 0")
        host.tick(5000)
        assert(host.principal() == "")
        if name ~= "malformed-code" then
            assert(host.caption(account) == "admin" and host.caption(code) == "rosebud")
            return
        end
        assert(host.caption(account) == "agent")
    else
        assert(not host.exists("useridscreen_codestitle"))
    end
    if custom_access(name) then input("tester", "practice") else input("admin", "rosebud") end
end

local function arrivals()
    assert(host.caption("menuscreen_subtitle") == "Test machine Main Menu")
    for index, page in ipairs({4, 3, 5}) do
        local suffix = " " .. (index - 1) .. " " .. page .. " " .. address
        local row, icon = "menuscreentext" .. suffix, "menuscreenimage" .. suffix
        assert(host.tooltip(row) == "" and host.tooltip(icon) == "")
        host.tick(332)
        assert(host.bounds(row, "x") < 140 and host.bounds(icon, "x") < 100)
        host.tick(1)
        assert(host.bounds(row, "x") == 140 and host.bounds(icon, "x") == 100)
        assert(host.bounds(row, "y") == 125 + (index - 1) * 30)
    end
end

local function replace_menu()
    local original = host.control(files)
    reload("routing")
    local updated = host.control(files)
    assert(updated ~= original)
    reload("invalid")
    reject("Rejected layout", files, updated)
    key("Space")
    assert(host.exists(close) and not host.exists(files))
    key("Escape")
    assert(host.exists(files) and not host.exists(close))
    key("Space")
    assert(host.exists(close), "Returning from Files lost the accepted entry")
    click(close)
    reload("original")
    key("Space")
    assert(host.exists(files) and not host.exists(close) and host.sounds(cue, -1) == 0)
    host.tick(1000)
end

local function list_routes(denied, epoch, disk)
    host.set("speed", 0)
    reload("lists")
    assert(not host.modal(), host.diagnostic())
    host.tick(1000)
    local world, menu, principal = host.record(), host.control(files), host.principal()
    local function same_access()
        assert(host.fact("access") == epoch and host.principal() == principal and host.destination() == address)
        assert(host.record() == world and host.disk() == disk)
    end
    local log_count = host.log_count()
    click(files)
    if denied then
        assert(not host.permitted("logs.read") and not host.exists("logscreen_close"))
        reject("Unsupported remote menu child", files, menu)
        same_access()
        return
    end

    assert(host.exists(close) and not host.exists(files),
           "Files did not replace menu: " .. tostring(host.exists(files)) .. " " .. tostring(host.modal()) .. " " ..
           host.diagnostic())
    assert(host.log_count() == log_count + 1, "Files did not record its entry")
    world = host.record()
    local fileControl = host.control(close)
    reload("wrong-list-adapter")
    reject("Remote menu destination does not match its adapter", close, fileControl)
    same_access()
    reload("lists")
    assert(host.control(close) ~= fileControl)
    key("F9")
    assert(host.exists(files) and not host.exists(close))
    same_access()

    host.tick(1000)
    click(logs)
    assert(host.exists("logscreen_close") and not host.exists(logs), host.diagnostic())
    assert(host.caption("logscreen_maintitle") == "Uplink Test Machine")
    key("F9")
    assert(host.exists(logs) and not host.exists("logscreen_close"))
    same_access()
end

local function reload_userid(world, disk)
    reload("invalid")
    local field = host.control(account)
    assert(not host.modal() and host.caption(account) == "" and host.caption(code) == "")
    input("admin", "rosebud")
    click("useridscreen_proceed")
    reject("Unsupported UserID landing", account, field)
    assert(host.caption(account) == "admin" and host.caption(code) == "rosebud")
    assert(host.principal() == "" and not host.tracing() and host.record() == world and host.disk() == disk)
    assert(host.sounds(replacement_cue, -1) == 0)

    reload("routes")
    assert(not host.modal() and host.caption(account) == "" and host.caption(code) == "")
    input("admin", "rosebud")
    click("useridscreen_proceed")
    assert(host.exists("fileserverscreen_file 0") and not host.exists(account))
    assert(host.principal() == "admin" and host.tracing() and host.disk() == disk)
    assert(host.sounds(replacement_cue, 40) == 1)
    assert(host.diagnostic() == "")
    return nil
end

local function run(name)
    local disk = dial(name)
    if host.contains(name, "connection-") then
        return check_connection(name, disk)
    end
    assert(not host.exists(account))
    if name == "welcome-failure" or name == "welcome-missing" then
        assert(host.destination() == "" and host.modal() and host.exists("linksscreen_link 0"))
        assert(not host.exists(body) and host.disk() == disk and host.sound_events(cue) == "")
        return nil
    end
    assert(host.sound_events(cue) == "cache")
    welcome(name)
    local world, field = host.record(), host.control(account)
    local replacement = name:sub(1, #"authentication-") == "authentication-"
    local feedback = replacement and replacement_cue or cue
    credentials(name, feedback)
    if name == "userid-reload" then return reload_userid(world, disk) end
    click("useridscreen_proceed")
    if name == "userid-files" or name == "userid-options-files" then
        assert(host.principal() == "admin" and host.tracing() and host.sounds(cue, 25) == 1)
        assert(host.exists("fileserverscreen_file 0") and not host.exists(account) and not host.exists(files))
        local logged_in = host.record()
        click(close)
        assert(host.exists(files) and host.principal() == "admin" and host.record() == logged_in)
        assert(host.disk() == disk and host.diagnostic() == "")
        return nil
    end
    local rejected_landing = ({
        ["userid-incompatible"] = "Unsupported UserID landing",
        ["userid-options-invalid"] = "Unsupported or repeated UserID landing option",
        ["userid-files-denied"] = "File server admission was denied",
    })[name]
    if rejected_landing then
        local error = host.diagnostic()
        assert(host.contains(error, rejected_landing), error)
        assert(host.principal() == "" and host.control(account) == field and host.modal())
        assert(not host.exists("fileserverscreen_file 0") and not host.tracing() and host.sounds(cue, -1) == 0)
        assert(host.record() == world and host.disk() == disk)
        return nil
    end
    if name == "menu-failure" or name == "permission-error" or name == "authentication-bad-cue" or
        name == "authentication-cue-view-failure" or name == "menu-route-mismatch" then
        if name == "menu-route-mismatch" then
            local error = host.diagnostic()
            assert(host.contains(error, "Menu does not match the current computer"), error)
        end
        assert(host.principal() == "" and host.control(account) == field and host.modal())
        assert(not host.exists("menuscreen_subtitle") and not host.tracing() and host.sounds(feedback, -1) == 0)
        assert(host.record() == world and host.disk() == disk)
        return nil
    end
    local custom = custom_access(name)
    assert(host.principal() == (custom and "tester" or "admin") and host.fact("security") == (custom and 7 or 1))
    assert(not host.exists(account) and host.tracing() == (not custom))
    assert(host.sounds(feedback, replacement and 40 or 25) == 1)
    if name == "form-failure" then assert(host.disk() == disk and host.diagnostic() == "") end
    local epoch = host.fact("access")
    arrivals()
    if name == "default" then host.capture("uplink-test-menu") end
    if name == "menu-reload" then replace_menu() end
    if name == "menu-list-routes" or name == "menu-list-denied" then
        list_routes(name == "menu-list-denied", epoch, disk)
        host.manifest("original")
        return nil
    end
    local row = host.control(files)
    if name == "stale" then
        assert(host.authenticate("admin", "rosebud") and host.fact("access") ~= epoch)
        host.activate(files)
        host.tick(1)
        assert(not host.exists(close) and host.record() == world and host.disk() == disk)
        return nil
    end
    if custom then
        assert(not host.permitted("logs.read") and host.permitted("console.open"))
        click(logs)
        assert(host.control(files) == row and not host.modal())
    end
    if name == "menu-child-files" then
        click("menuscreentext 2 5 " .. address)
        assert(host.exists(close) and not host.exists(files) and not host.exists("console_typehere"), host.diagnostic())
        click(close)
        assert(host.exists(files) and not host.exists(close))
        assert(host.fact("access") == epoch and not host.modal() and host.record() == world and host.disk() == disk)
        return nil
    end
    if name == "menu-child-hide-console" then
        local before = host.record()
        click("menuscreentext 2 5 " .. address)
        assert(host.modal() and host.control(files) == row and not host.exists("console_typehere"))
        assert(host.fact("access") == epoch and host.record() == before and host.disk() == disk)
        click("msgbox_close")
        click(files)
        assert(host.exists(close) and not host.exists("console_typehere"))
        return nil
    end
    if name == "menu-child-rejected" then
        local before = host.record()
        click(files)
        reject("Unsupported remote menu child", files, row)
        assert(not host.exists(close) and not host.exists("console_typehere"))
        assert(host.fact("access") == epoch and host.record() == before and host.disk() == disk)
        return nil
    end
    local map_mode = name == "default" or name == "menu-child-map-keep" or name == "menu-child-map-invalid"
    if map_mode then
        click("worldmap_smallmap")
        local map, exit = host.control("worldmap_largemap"), host.control("worldmap_close")
        local before = host.record()
        local function open_files()
            host.activate(files)
            host.point_at("worldmap_close")
            assert(host.fact("access") == epoch and host.principal() == "admin")
            assert(host.record() == before and host.disk() == disk)
        end
        if name == "menu-child-map-invalid" then
            open_files()
            reject("Invalid remote menu child map handoff", files, row)
            assert(host.control("worldmap_largemap") == map and host.control("worldmap_close") == exit)
            assert(not host.exists(close))
            click("worldmap_close")
            click(files)
        else
            if name == "menu-child-map-keep" then
                host.reserve(close)
                local reserved = host.control(close)
                open_files()
                local diagnostic = host.diagnostic()
                assert(diagnostic ~= "" and host.modal(), diagnostic)
                assert(host.control(close) == reserved and host.control(files) == row)
                assert(host.control("worldmap_largemap") == map and host.control("worldmap_close") == exit)
                click("msgbox_close")
                host.release(close)
            end
            open_files()
            assert(host.exists(close) and not host.exists(files), host.diagnostic())
            local file = host.control("fileserverscreen_file 0")
            host.activate_retired(row)
            if name == "menu-child-map-keep" then
                assert(host.control("worldmap_largemap") == map and host.control("worldmap_close") == exit)
                click("worldmap_close")
            else
                host.activate_retired(exit)
            end
            assert(host.control("fileserverscreen_file 0") == file)
        end
        assert(not host.exists("worldmap_largemap") and host.exists("worldmap_smallmap"))
    elseif name == "menu-route-choice" then
        key("Space")
    else
        click(files)
    end
    assert(not host.modal() and host.exists("fileserverscreen_file 0") and not host.exists(files))
    if name == "default" then host.capture("uplink-test-files") end
    click(close)
    assert(host.control(files) ~= row and not host.exists("fileserverscreen_file 0"))
    if name == "menu-route-choice" then
        key("Space")
        assert(host.exists("fileserverscreen_file 0") and not host.exists(files))
        click(close)
    end
    assert(host.fact("access") == epoch and host.diagnostic() == "")
    assert(host.record() == world and host.disk() == disk)
    click("worldmap_connect")
    assert(host.fact("connected") == 0 and host.principal() == "" and not host.exists(files) and host.disk() == disk)
    return nil
end

return {cases = cases, run = run}
