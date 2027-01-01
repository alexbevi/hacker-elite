-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "458.615.48.651"
local admin = "menuscreentext 1 3 " .. address
local logs = "menuscreentext 0 5 " .. address
local admin_exit = "menuscreentext 1 1 " .. address
local field = "passwordscreen_password"
local recall = "passwordscreen_codes"
local secret = "raw-private-password"
local saved = "NAME:'wrong' CODE:'" .. secret .. "'"
local cue = "sounds/login.wav"
local replacement_cue = "sounds/fixture-login.wav"
local tool = "Password_Breaker"

local function cases(synthetic)
    local function add(name, pack, development)
        host.scenario(name, "en", pack or "", "", development or "", 12345, false)
    end
    add("password-panel", "password-panel")
    if synthetic then
        add("password-default")
        add("public-form-variant", "", "public-form-variant")
        add("password-map-keep", "password-map-keep")
        add("password-map-invalid", "password-map-invalid")
        host.scenario("password-map-failed-view", "en", "password-map-keep", "password-entry-failure", "", 12345, false)
        add("password-empty")
        add("password-tool", "", "passcode")
        add("password-submit", "", "passcode")
        add("password-submit-tool", "", "passcode")
        add("password-landing-reload", "", "passcode")
        add("password-denied", "", "password-denied")
        add("password-direct-logs", "password-direct-logs")
        add("password-legacy-logs", "password-legacy-logs")
        add("password-explicit-admin", "password-explicit-admin")
        add("password-invalid-landing", "password-invalid-landing")
        add("password-cross-site-landing", "password-cross-site-landing")
        add("admin-legacy-logs", "admin-legacy-logs")
        add("admin-wrong-records", "admin-wrong-records")
        add("internic-navigation", "internic-navigation")
        add("internic-command", "internic-command")
        host.scenario("internic-command-denied", "en", "internic-command", "password-denied", "", 12345, false)
        host.scenario("internic-navigation-denied", "en", "internic-navigation", "password-denied", "", 12345, false)
        add("password-legacy-menu", "password-legacy-menu")
        add("password-cross-site-menu", "password-cross-site-menu")
        host.scenario("password-direct-denied", "en", "password-direct-logs", "password-denied", "", 12345, false)
        host.scenario("password-direct-view-failure", "en", "password-direct-logs", "password-logs-failure", "", 12345, false)
        for _, name in ipairs({"password-custom", "password-error", "password-entry-failure",
                               "password-menu-failure", "password-logs-failure"}) do
            add(name, name)
        end
    else
        add("password-retail")
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function key(name)
    host.key(name, false)
end

local function wait()
    for _ = 1, 12 do host.tick(110) end
end

local function connect(name)
    local code = secret
    if name == "password-empty" then code = "" end
    if name == "password-tool" or name == "password-submit-tool" then code = "r" end
    host.fixed_sites()
    host.password_site(address, code, 70)
    host.codes(address, saved)
    host.remember(address, "other", secret)
    host.install(tool, 4)
    host.set("speed", 1)
    host.save()
    host.reopen()
    click("okbutton 0 0 127.0.0.1")
    wait()
    click("linksscreen_link " .. host.link(address))
    local map
    if name == "password-map-keep" then
        click("worldmap_smallmap")
        map = host.control("worldmap_largemap")
    end
    for _ = 1, 30 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    assert(host.destination() == address and host.principal() == "", host.diagnostic())
    if map then
        assert(host.control("worldmap_largemap") == map and host.caption("worldmap_connect") == "Disconnect")
        click("worldmap_close")
    end
    click("messagescreen_click 1 " .. address)
    wait()
    assert(host.sound_events(cue) == "")
end

local function replacement_navigation(name)
    return name == "internic-navigation" or name == "internic-navigation-denied"
end

local map_handoff = {
    ["password-default"] = "collapse",
    ["password-map-keep"] = "keep",
    ["password-map-invalid"] = "invalid",
    ["password-map-failed-view"] = "failed-view",
}

local function open_form(name, before)
    local menu, access = host.control(admin), host.fact("access")
    local handoff = map_handoff[name]
    if handoff then
        click("worldmap_smallmap")
        wait()
        local expanded, close = host.control("worldmap_largemap"), host.control("worldmap_close")
        host.activate(admin)
        host.tick(1)
        if handoff == "invalid" or handoff == "failed-view" then
            local error = host.diagnostic()
            assert(host.modal() and host.control(admin) == menu and not host.exists(field), error)
            assert(host.control("worldmap_largemap") == expanded and host.control("worldmap_close") == close)
            assert(host.record() == before and host.fact("access") == access)
            if handoff == "invalid" then
                assert(host.contains(error, "Invalid remote page map handoff"), error)
            else
                assert(error ~= "")
            end
            return false
        end
        if handoff == "keep" then
            assert(host.exists(field) and host.control("worldmap_largemap") == expanded
                and host.control("worldmap_close") == close and not host.exists("worldmap_smallmap"))
            local candidate = host.control(field)
            click("worldmap_close")
            assert(host.control(field) == candidate, "Closing the map replaced the retained password form")
        end
    elseif replacement_navigation(name) then
        click("menuscreentext 0 2 " .. address)
    else
        click(admin)
    end
    if name == "password-entry-failure" or name == "password-cross-site-menu" then
        assert(host.modal() and host.control(admin) == menu and not host.exists(field) and host.record() == before)
        if name == "password-cross-site-menu" then
            local error = host.diagnostic()
            assert(host.contains(error, "Invalid public menu destination"), error)
            assert(host.destination() == address and host.fact("access") == access and host.sound_events(cue) == "")
        end
        return false
    end
    assert(host.exists(field) and not host.exists("worldmap_close"), host.diagnostic())
    if name == "password-panel" then
        assert(host.caption("passwordscreen_panel_heading") == "Selected panel é")
    end
    assert(host.bounds(field, "x") == 206 and host.bounds(field, "y") == 251)
    assert(host.bounds(field, "w") == 145 and host.bounds(field, "h") == 14)
    assert(not host.exists("useridscreen_name") and not host.exists("useridscreen_proceed"))
    assert(host.caption(recall) == saved)
    local input = host.control(field)
    key("Escape")
    assert(host.control(field) == input)
    if name == "password-error" then
        host.tick(110)
        assert(host.modal() and host.diagnostic() ~= "" and host.principal() == "" and host.record() == before)
        return false
    end
    return true
end

local function check_input(name, before)
    click(recall)
    -- Split the third frame at 250 ms without changing the map animation cadence.
    host.tick(110)
    host.tick(110)
    host.tick(29)
    assert(host.caption(field) ~= "wrong")
    host.tick(1)
    assert(host.caption(field) == "wrong" and host.principal() == "")
    host.tick(80)
    click(field)
    key("Escape")
    host.text_input("wrong")
    key("Return")
    host.tick(110)
    assert(host.caption(field) == "wrong\n" and host.principal() == "" and host.record() == before)
    key("Escape")
    if name == "password-default" or name == "password-retail" or name == "password-panel" then
        host.capture("internic-password-" .. name)
    end
end

local function target(input)
    click("hud_software")
    host.tick(660)
    click("hud_swmenu 4")
    host.tick(660)
    click(host.find_control("hud_software ", tool))
    local id = host.instance(tool)
    assert(id > 0)
    click("passwordbreaker " .. id)
    click(input)
    assert(host.targeted(tool) and host.principal() == "")
end

local function reload(manifest)
    host.manifest(manifest)
    key("F5")
end

local function replace(before)
    local old = host.control(field)
    host.text_input("pending")
    assert(host.caption(field) == "pending")
    for _, test in ipairs({{"moving", "Missing stationary password field"}, {"bad-source", "Password requires"}}) do
        reload(test[1])
        assert(host.modal() and host.contains(host.diagnostic(), test[2]) and not host.exists("moving"))
        assert(host.control(field) == old and host.caption(field) == "pending")
        host.dismiss()
    end
    reload("replacement")
    local input = "passcode_entry"
    assert(not host.exists(field) and host.bounds(input, "x") == 180 and host.caption(input) == "")
    assert(not host.modal() and host.principal() == "" and host.record() == before)
    click("passcode_skip")
    assert(host.modal() and host.contains(host.diagnostic(), "Password action failed"))
    assert(host.principal() == "" and host.record() == before)
    host.dismiss()
    click("passcode_recall")
    host.tick(110)
    assert(host.caption(input) == "wrong" and host.principal() == "")
    click(input)
    key("Escape")
    assert(host.caption(input) == "")
    target(input)
    local previous = host.control(input)
    reload("routing")
    assert(host.control(input) ~= previous and not host.modal(), host.diagnostic())
    host.tick(110)
    assert(host.instance(tool) == 0 and host.caption(input) == "" and host.principal() == "")
    click("passcode_recall")
    host.tick(110)
    assert(host.caption(input) == "")
    click("passcode_skip")
    host.tick(110)
    assert(host.caption(input) == "wrong" and not host.modal())
    click(input)
    key("Escape")
    target(input)
    for _ = 1, 200 do
        if host.principal() ~= "" then break end
        host.tick(110)
    end
    assert(host.instance(tool) == 0)
    host.manifest("original")
end

local function managed_submission(name, before)
    reload("bad-submit")
    local input = "passcode_entry"
    assert(host.exists(input) and not host.modal(), host.diagnostic())
    host.tick(1)
    host.tick(1)
    local diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "Password submission policy failed"), diagnostic)
    assert(host.exists(input) and host.principal() == "" and host.record() == before)
    host.dismiss()

    local rejected = host.control(input)
    reload("manual")
    assert(not host.modal() and host.control(input) ~= rejected, host.diagnostic())
    if name == "password-submit-tool" then
        target(input)
        for _ = 1, 200 do
            if host.instance(tool) == 0 and host.caption(input) == "r" then break end
            host.tick(110)
        end
        assert(host.instance(tool) == 0 and host.caption(input) == "r" and host.principal() == "")
    else
        click(input)
        host.text_input(secret)
        host.tick(110)
        assert(host.caption(input) == secret and host.principal() == "" and host.record() == before)
    end

    host.set("speed", 0)
    click("passcode_skip")
    host.tick(1)
    host.set("speed", 1)
    host.tick(1)
    assert(host.exists(input) and host.principal() == "", "Paused submit was carried into a later frame")
    click("passcode_skip")
    host.tick(1)
    assert(host.principal() == "Admin" and not host.exists(input), host.diagnostic())
    host.manifest("original")
    return true
end

local function reload_landing(before)
    local input = "passcode_entry"
    local access, count = host.fact("access"), host.log_count()
    local function submit(variant)
        reload(variant)
        assert(not host.modal() and host.caption(input) == "", host.diagnostic())
        local control = host.control(input)
        click(input)
        host.text_input(secret)
        click("passcode_skip")
        host.tick(1)
        return control
    end

    local rejected = submit("landing-invalid")
    local error = host.diagnostic()
    assert(host.modal() and host.contains(error, "Password destination preparation failed"), error)
    assert(host.control(input) == rejected and host.caption(input) == secret)
    assert(host.principal() == "" and host.fact("access") == access and host.log_count() == count)
    assert(host.record() == before and host.sounds(replacement_cue, -1) == 0)
    host.dismiss()

    submit("landing-logs")
    host.manifest("original")
    return true
end

local function authenticate(name, before)
    if name == "password-landing-reload" then return reload_landing(before) end
    if name == "password-submit" or name == "password-submit-tool" then
        return managed_submission(name, before)
    end
    if name == "password-empty" then
        host.tick(110)
        return true
    end
    check_input(name, before)
    if name == "password-tool" then
        replace(before)
        return true
    end
    local input = host.control(field)
    host.text_input(name == "password-custom" and "Lua-password" or secret)
    host.tick(110)
    if name == "password-menu-failure" or name == "password-invalid-landing" or name == "password-cross-site-landing" or
        name == "password-direct-denied" or name == "password-direct-view-failure" then
        local error = host.diagnostic()
        assert(host.modal() and host.contains(error, "Password destination preparation failed"), error)
        assert(host.control(field) == input)
        assert(not host.exists("menuscreen_subtitle") and host.principal() == "" and host.record() == before)
        assert(host.sounds(cue, -1) == 0)
        return false
    end
    return true
end

local function administration(name, count)
    local custom = name == "password-custom"
    assert(host.principal() == (custom and "Lua Admin" or "Admin"), host.diagnostic())
    assert(host.fact("security") == (custom and 2 or 1) and host.caption("menuscreen_subtitle") == "Admin menu")
    assert(not host.exists(field) and not host.exists("passcode_entry"))
    assert(host.log_count() == count + 1 and host.last_log() == "Password authentication accepted")
    assert(host.fact("logType") == 1 and host.fact("logSuspicious") == 0)
    assert(host.sounds(cue, 25) == 1)
    if name == "password-denied" then
        local row, epoch, world = host.control(logs), host.fact("access"), host.record()
        key("F5")
        assert(host.control(logs) ~= row and host.principal() == "Admin" and host.fact("access") == epoch)
        assert(host.record() == world and host.caption("menuscreen_subtitle") == "Admin menu")
    end
    wait()
    local capture = name == "password-default" or name == "password-retail"
    if capture then host.capture("internic-admin-" .. name) end
    local authenticated, row, access = host.record(), host.control(logs), host.fact("access")
    if name == "public-form-variant" then
        local title = "menuscreen_maintitle"
        assert(host.caption(title) == "InterNIC")
        reload("wrong-phase")
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, "Public service form adapter does not match"), diagnostic)
        assert(host.control(logs) == row and host.record() == authenticated and host.fact("access") == access)
        host.dismiss()

        reload("reloaded")
        assert(not host.modal() and host.caption(title) == "Stock Market", host.diagnostic())
        click(logs)
        assert(host.exists("logscreen_close"), host.diagnostic())
        click("logscreen_close")
        wait()
        assert(host.caption(title) == "Stock Market" and host.exists(logs))
        assert(host.fact("access") == access and host.principal() == "Admin" and host.record() == authenticated)
        return
    end
    local alias = name == "internic-command" or name == "internic-command-denied"
    if replacement_navigation(name) or alias then
        local exit = host.control(admin_exit)
        click(admin_exit)
        if name == "internic-navigation-denied" or name == "internic-command-denied" then
            local error = host.diagnostic()
            local expected = alias and "Invalid public menu destination" or "Unavailable public menu navigation destination"
            assert(host.contains(error, expected), error)
            assert(host.modal() and host.control(admin_exit) == exit and not host.exists("logscreen_close"))
            host.dismiss()
        else
            assert(not host.modal() and host.exists("logscreen_close") and not host.exists(admin_exit), host.diagnostic())
            click("logscreen_close")
            wait()
            assert(host.exists(admin_exit) and not host.exists("logscreen_close"))
        end
        assert(host.fact("access") == access and host.principal() == "Admin" and host.record() == authenticated)
        return
    end
    click(logs)
    if name == "admin-wrong-records" then
        local error = host.diagnostic()
        assert(host.contains(error, "Invalid public menu destination"), error)
        assert(host.modal() and host.control(logs) == row and host.record() == authenticated)
        assert(host.fact("access") == access and host.principal() == "Admin")
        assert(not host.exists("logscreen_close") and host.sound_events(cue) == "")
        host.dismiss()
    elseif name == "password-denied" or name == "password-logs-failure" then
        assert(host.control(logs) == row and not host.exists("logscreen_close") and host.record() == authenticated)
        assert(host.modal() == (name == "password-logs-failure"))
        if host.modal() then
            assert(host.diagnostic() ~= "")
            host.dismiss()
        end
    else
        assert(host.exists("logscreen_close") and not host.exists(logs))
        assert(host.caption("logscreen_subtitle") == "Log Screen")
        if capture then host.capture("internic-logs-" .. name) end
        key("Escape")
        wait()
        assert(host.exists(logs) and host.record() == authenticated)
        click(logs)
        click("logscreen_close")
        wait()
    end
    click(admin_exit)
    wait()
    assert(host.exists(admin) and host.record() == authenticated)
end

local function run(name)
    connect(name)
    local before, count, disk = host.record(), host.log_count(), host.disk()
    if not open_form(name, before) or not authenticate(name, before) then
        assert(host.disk() == disk and host.principal() == "")
        return nil
    end
    if name == "password-direct-logs" or name == "password-legacy-logs" or name == "password-landing-reload" then
        assert(host.principal() == "Admin" and host.fact("security") == 1, host.diagnostic())
        assert(host.exists("logscreen_close") and not host.exists(field) and not host.exists(logs))
        assert(host.log_count() == count + 1 and host.last_log() == "Password authentication accepted")
        if name == "password-landing-reload" then
            assert(not host.exists("passcode_entry") and host.sounds(replacement_cue, 40) == 1)
        else
            assert(host.sounds(cue, 25) == 1)
        end
        local authenticated = host.record()
        key("Escape")
        wait()
        assert(host.exists(logs) and host.principal() == "Admin" and host.record() == authenticated)
    else
        administration(name, count)
    end
    click("worldmap_connect")
    click("disconnectedscreen_click 0 127.0.0.1")
    wait()
    assert(host.diagnostic() == "" and host.disk() == disk)
    if name == "password-default" or name == "password-custom" then host.checkpoint() end
    return nil
end

local function resume()
    assert(host.destination() == "" and host.principal() == "" and host.fact("tasks") == 0)
    assert(host.record() == host.expected())
    return nil
end

return { cases = cases, run = run, resume = resume }
