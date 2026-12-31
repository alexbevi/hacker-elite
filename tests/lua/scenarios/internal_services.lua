-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "128.185.0.8"
local first = "menuscreentext 0 11 " .. address
local icon = "menuscreenimage 0 11 " .. address
local admin = "menuscreentext 7 13 " .. address
local account, code = "useridscreen_name", "useridscreen_code"
local login_cue = "sounds/login.wav"
local password = "scenario-private-key"

local function cases(synthetic)
    local function add(name, pack, preview, locale)
        host.scenario(name, locale or "en", pack or "", "", synthetic and preview or "", 12345, false)
    end
    add("default", "", "shortcuts")
    add("admin-code", "", "signin")
    if synthetic then
        add("userid-return-policy", "", "signin")
        add("userid-pointer-submit", "", "signin")
        add("form-failure")
        add("task-attachment-default")
        add("task-attachment-news", "task-attachment-news")
        add("task-attachment-invalid", "task-attachment-invalid")
        add("task-attachment-deferred", "task-attachment-deferred")
        add("task-attachment-selection", "task-attachment-selection", "task-attachment-reload")
        add("task-attachment-duplicate", "task-attachment-duplicate")
        add("task-attachment-route", "task-attachment-route")
        add("task-attachment-legacy-router", "task-attachment-legacy-router")
        for _, name in ipairs({"remote-requests-default", "remote-requests-return-first", "remote-requests-invalid"}) do
            add(name, name)
        end
        add("remote-requests-reload", "", "remote-requests-reload")
    end
    add("stale")
    add("custom", "org.example.authentication")
    add("fallback", "", "", "fr")
    for _, name in ipairs({"translated", "menu-failure", "permission-error"}) do add(name, name) end
    for _, name in ipairs({"malformed-code", "multiple-codes", "no-known-code", "map"}) do add(name) end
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
    local diagnostic = host.diagnostic()
    assert(host.contains(diagnostic, reason), diagnostic)
    assert(host.modal() and host.control(id) == control and not host.exists("partial"))
    click("msgbox_close")
end

local function connect(name)
    host.set("speed", 1)
    if name == "admin-code" then host.codes(address, "CODE:'administrator'") end
    if name == "malformed-code" then host.codes(address, "unparseable 'one' quote'") end
    if name == "no-known-code" then host.codes(address, "") end
    if name == "multiple-codes" then host.remember(address, "other-account", "wrong-code") end
    host.save()
    host.reopen()
    local disk = host.disk()
    click("okbutton 0 0 127.0.0.1")
    host.advance(1000)
    local link = host.link(address)
    assert(link >= 0)
    if name == "form-failure" then host.graphic("userid.tif", false) end
    if name == "map" then
        click("worldmap_smallmap")
        host.advance(1000)
        click("worldmap " .. address)
        click("worldmap_connect")
    else
        click("linksscreen_link " .. link)
    end
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.advance(110)
    end
    if name == "form-failure" then
        host.graphic("userid.tif", true)
        assert(host.fact("connected") == 0 and host.principal() == "" and host.modal())
        assert(host.exists("linksscreen_link 0") and not host.exists(account) and host.disk() == disk)
        return nil
    end
    assert(host.destination() == address and host.principal() == "" and not host.modal())
    assert(host.caption(account) == "" and host.caption(code) == "")
    return disk
end

local function replace_login()
    click(code .. " 0")
    host.advance(100)
    reload("replacement")
    local field = host.control("account")
    assert(not host.exists(code))
    host.advance(1000)
    assert(host.caption("account") == "", "Retired prefill wrote the new form")
    click("recall")
    host.advance(49)
    assert(host.caption("account") == "gues")
    host.advance(81)
    assert(host.caption("account") == "guest" and host.caption("pin") == "administrator")
    assert(host.principal() == "")
    reload("invalid")
    reject("Rejected layout", "account", field)
    key("Return")
    assert(host.principal() == "" and host.caption("notice") ~= "")
    click("bypass")
    reject("Invalid UserID command", "account", field)
    assert(host.principal() == "")

    reload("routing")
    local routed = host.control("account")
    assert(routed ~= field and host.caption("pin") == "")
    click("bypass")
    host.advance(200)
    assert(host.caption("account") == "guest" and host.caption("pin") == "administrator")
    click("account")
    key("Escape")
    host.text_input("agent")
    key("Tab")
    key("Escape")
    host.text_input(password)
    assert(host.caption("account") == "agent", "Name edit failed before reload")
    assert(host.caption("pin") == password, "Code edit failed before reload")
    reload("bad-source")
    reject("UserID requires", "account", routed)
    assert(host.caption("account") == "agent" and host.caption("pin") == password)
    key("Return")
    assert(host.principal() == "" and host.caption("notice") ~= "" and not host.modal())
    reload("original")
    assert(not host.exists("account") and host.caption(account) == "" and host.caption(code) == "")
end

local function input(name, secret, submit)
    click(account)
    key("Escape")
    host.text_input(name)
    key("Tab")
    key("Escape")
    host.text_input(secret)
    if submit then key("Return") end
end

local function return_policy(pointer, disk)
    local world, access = host.record(), host.fact("access")
    local stale = host.control("useridscreen_proceed")
    reload("return-policy")
    local field = host.control("account")
    assert(not host.modal() and not host.exists(account))
    click("account")
    host.text_input("Agent")
    key("Tab")
    host.text_input(password)

    local function pending(label)
        assert(host.principal() == "" and host.fact("access") == access, label .. " submitted credentials")
        assert(host.control("account") == field and host.caption("notice") == "" and not host.modal())
        assert(host.record() == world and host.disk() == disk)
    end

    host.activate_retired(stale)
    pending("Retired control")
    reload("invalid")
    reject("Rejected layout", "account", field)
    key("Return")
    pending("Return")
    host.key("Keypad Enter", true)
    pending("Repeated keypad Enter")
    click("pin")
    host.preedit("preedit", 0, 7)
    key("Keypad Enter")
    pending("Keypad Enter during composition")
    key("Escape")
    if pointer then click("enter") else key("Keypad Enter") end
    assert(host.principal() == "Agent" and host.fact("access") ~= access and host.exists("menuscreen_subtitle"))
    assert(host.sounds(login_cue, 25) == 1 and host.disk() == disk)
    host.manifest("original")
end

local function repeated(char, length)
    local text = ""
    for _ = 1, length do text = text .. char end
    return text
end

local function credentials(name)
    if name == "default" then
        input(repeated("a", 128), repeated("b", 64), true)
        assert(host.principal() == "" and #host.caption(account) == 127 and #host.caption(code) == 63)
    end
    input("agent", password, true)
    host.advance(1500)
    assert(host.principal() == "" and host.caption("useridscreen_message") ~= "" and not host.tracing())
    assert(host.sounds(login_cue, -1) == 0, "Denied credentials played the login cue")
    if name == "multiple-codes" then
        assert(not host.exists(code .. " 2"))
        click(code .. " 1")
        host.advance(5000)
        assert(host.principal() == "" and host.caption(account) == "other-account" and host.caption(code) == "wrong-code")
    end
    if name == "no-known-code" then
        assert(not host.exists("useridscreen_codestitle"))
    else
        click(code .. " 0")
        if name == "default" then
            key("Return")
            assert(host.principal() == "", "Return completed a pending prefill")
            host.set("speed", 0)
        end
        host.advance(5000)
        host.set("speed", 1)
        assert(host.principal() == "", "Prefill submitted credentials")
        if name == "malformed-code" then
            assert(host.caption(account) == "agent")
        elseif name == "admin-code" then
            assert(host.caption(account) == "admin")
        else
            assert(host.caption(account) == "Agent" and host.caption(code) == password)
            return
        end
    end
    input("Agent", password, false)
end

local function arrivals()
    assert(host.tooltip(first) ~= "" and host.tooltip(first) == host.tooltip(icon))
    assert(host.bounds(first, "x") == -300 and host.bounds(icon, "x") == -350)
    host.advance(124)
    assert(host.bounds(first, "x") < 140 and host.bounds(icon, "x") < 100)
    host.advance(1)
    assert(host.bounds(first, "x") == 140 and host.bounds(icon, "x") == 100 and host.bounds(icon, "y") == 130)
    host.advance(874)
    assert(host.bounds(admin, "x") < 140)
    host.advance(1)
    assert(host.bounds(admin, "x") == 140)
end

local function replace_menu()
    reload("replacement")
    local original = host.control("read")
    assert(host.bounds("read", "x") == 120 and not host.exists(first))
    host.ui_module("move", "metrics")
    key("F5")
    local read = host.control("read")
    assert(host.bounds("read", "x") == 137 and original ~= read)
    local function invalid(source, reason)
        host.ui_module(source, "metrics")
        key("F5")
        reject(reason, "read", read)
    end
    invalid("invalid", "metrics.lua")
    invalid("multiple", "one exports table")
    invalid("side-effect", "host calls require")
    invalid("loop", "instruction")
    host.ui_module("move", "metrics")
    key("Return")
    assert(host.diagnostic() == "" and not host.modal() and host.control("read") == read)
    click("forbidden")
    reject("Unavailable menu operation", "read", read)
    reload("invalid")
    reject("Rejected layout", "read", read)
    click("read")
    assert(host.exists("news_exit") and not host.exists("read"))
    click("news_exit")
    assert(host.exists("read") and not host.exists(first), "Child return discarded the selected menu")
    reload("routing")
    key("Space")
    assert(host.exists("news_exit") and not host.exists("read"), "Entry ignored the pack shortcut")
    click("news_exit")
    assert(host.exists("read") and not host.exists(first))
    reload("original")
end

local function competing_remote_requests(return_first)
    local menu = "menuscreentext 6 20 " .. address
    host.advance(1000)
    click(menu)
    local retired = host.control("request-fail")
    local epoch = host.fact("access")
    host.set("speed", 0)
    local world = host.record()
    host.activate("request-fail")
    host.activate("request-close")
    assert(host.control("request-fail") == retired and not host.modal())
    host.tick(1)

    local diagnostic = host.diagnostic()
    if return_first then
        assert(diagnostic == "" and not host.modal(), diagnostic)
    else
        assert(host.contains(diagnostic, "Fixture remote view action failed") and host.modal(), diagnostic)
        host.dismiss()
    end
    assert(host.exists(menu) and not host.exists("request-fail"))
    host.activate_retired(retired)
    host.tick(1)
    assert(host.record() == world and host.fact("access") == epoch)
    assert(not host.modal() and host.diagnostic() == "")
end

local function task_attachment(name)
    host.install_gateway_device("Gateway Motion Sensor")
    host.install("Motion_Sensor", 2)
    local sensor = "motionsensor_main " .. host.run_software("Motion_Sensor", 1)
    host.tick(1)
    host.activate("svb_priority 0")
    host.point_at(account)
    local retained = host.control(sensor)

    host.install("IP_Lookup", 1)
    local lookup = host.run_software("IP_Lookup", 1)
    assert(lookup > 0)
    local missing = "iplookup_close " .. lookup
    local sibling
    if name == "task-attachment-selection" then
        sibling = "iplookup_close " .. host.run_software("IP_Lookup", 1)
    end
    host.tick(1)
    assert(host.exists("svb_priority 1") and not host.exists(missing))

    local before, login = host.record(), host.control(account)
    local menu = "menuscreen_subtitle"
    host.reserve(menu)
    click("useridscreen_proceed")
    local diagnostic = host.diagnostic()
    assert(diagnostic ~= "" and not host.contains(diagnostic, "Invalid Desktop task view attachment"), diagnostic)
    assert(host.modal() and host.control(account) == login and host.control(sensor) == retained)
    assert(host.record() == before and host.principal() == "" and not host.exists(missing))
    host.release(menu)
    host.dismiss()
    host.tick(1)
    assert(not host.exists(missing), "A rejected page queued task window attachment")

    click("useridscreen_proceed")
    assert(host.principal() == "Agent" and host.exists(menu) and host.control(sensor) == retained)
    diagnostic = host.diagnostic()
    local attached_on_login = name == "task-attachment-default" or name == "task-attachment-legacy-router"
    assert(host.exists(missing) == attached_on_login, diagnostic)
    if name == "task-attachment-route" then
        assert(diagnostic == "" and not host.exists(missing))
        host.activate("svb_priority 1")
        host.tick(1)
        local opened = host.control(missing)
        host.advance(1000)
        click(first)
        assert(host.exists("news_exit") and host.control(missing) == opened and host.control(sensor) == retained)
    elseif name == "task-attachment-deferred" then
        assert(diagnostic == "" and not host.exists(missing))
        host.remove_task("Motion_Sensor")
        host.tick(1)
        local attached = host.control(missing)
        host.tick(1)
        assert(host.control(missing) == attached)
    elseif name == "task-attachment-invalid" then
        assert(host.contains(diagnostic, "Invalid Desktop task view attachment"), diagnostic)
        host.activate("svb_priority 1")
        host.point_at("hud_sendmail")
        assert(host.exists(missing) and host.control(sensor) == retained)
    elseif name == "task-attachment-selection" then
        assert(diagnostic == "" and host.exists(sibling) and not host.exists(missing))
        local attached = host.control(sibling)
        host.point_at(sibling)
        reload("moved")
        assert(not host.modal() and host.bounds(sibling, "x") == 530 and host.control(sibling) ~= attached)
        assert(host.control(sensor) == retained and not host.exists(missing))
        host.activate_retired(attached)
        host.tick(1)
        assert(host.exists(sibling))
        click(sibling)
        assert(not host.exists(sibling) and host.exists("svb_priority 1"))
        host.activate("svb_priority 1")
        host.tick(1)
        assert(host.exists(missing) and host.control(sensor) == retained)
    elseif name == "task-attachment-duplicate" then
        assert(host.contains(diagnostic, "duplicate task attachment"), diagnostic)
        assert(not host.exists(missing) and host.exists("svb_priority 1"))
        host.tick(1)
        if host.modal() then host.dismiss() end
        host.activate("svb_priority 1")
        host.point_at("hud_sendmail")
        assert(host.exists(missing) and host.control(sensor) == retained, host.diagnostic())
    else
        assert(diagnostic == "", diagnostic)
        host.advance(1000)
        click(first)
        assert(host.exists("news_exit") and host.exists(missing) and host.control(sensor) == retained)
    end
    assert(host.diagnostic() == "" and not host.modal())
end

local function run(name)
    local disk = connect(name)
    if not disk then return nil end
    if name == "userid-return-policy" or name == "userid-pointer-submit" then
        return_policy(name == "userid-pointer-submit", disk)
        return nil
    end
    if name == "remote-requests-invalid" then
        local diagnostic = host.diagnostic()
        assert(host.contains(diagnostic, "Invalid Desktop remote request order"), diagnostic)
    end
    local world, field = host.record(), host.control(account)
    if name == "admin-code" and host.development() then
        replace_login()
        assert(host.record() == world and host.disk() == disk)
    end
    credentials(name)
    if host.contains(name, "task-attachment-") then
        task_attachment(name)
        return nil
    end
    click("useridscreen_proceed")
    if name == "menu-failure" or name == "permission-error" then
        assert(host.principal() == "" and host.control(account) == field and host.modal())
        assert(not host.exists("menuscreen_subtitle") and not host.tracing() and host.sounds(login_cue, -1) == 0)
        assert(host.record() == world and host.disk() == disk, "Failed menu published a login")
        return nil
    end
    local epoch = host.fact("access")
    assert(host.principal() == "Agent" and host.fact("security") == (name == "custom" and 8 or 5))
    assert(host.exists("menuscreen_subtitle") and not host.exists(account) and not host.tracing())
    assert(host.sounds(login_cue, 25) == 1)
    if name == "remote-requests-reload" then
        competing_remote_requests(false)
        host.write_lua_source("order", [[return {order = function()
            return "gateway-form voice-analysis company-contacts password public-service retained-lan "
                .. "view-selection view-command view-return view-errors view-transition stock-market account-registration "
                .. "bank-transfer console challenge-errors computer-errors computer-continue computer-login challenge-choice"
        end}]])
        key("Shift+Alt+F5")
        local diagnostic = host.diagnostic()
        assert(diagnostic == "" and not host.modal(), diagnostic)
        competing_remote_requests(true)
        return nil
    end
    if host.contains(name, "remote-requests-") then
        competing_remote_requests(name == "remote-requests-return-first")
        return nil
    end
    if name == "default" then
        arrivals()
        if host.development() then replace_menu() end
        assert(host.fact("access") == epoch and host.record() == world and host.disk() == disk)
    end
    host.advance(1000)
    local row = host.control(first)
    assert(host.bounds(first, "x") == 140 and host.bounds(first, "y") == 125)
    if name == "stale" then
        assert(host.login() and host.fact("access") ~= epoch)
        host.activate(first)
        assert(not host.exists("news_exit") and host.record() == world and host.disk() == disk,
               "Retired controls followed the same account into a new grant")
        return nil
    end
    click(admin)
    if name == "custom" then click("menuscreentext 3 7 " .. address) end
    assert(host.control(first) == row and not host.modal(), "A denied row handled input")
    click(name == "default" and icon or first)
    assert(host.principal() == "Agent" and host.exists("news_date") and host.exists("news_subject") and not host.exists(first))
    click("news_exit")
    assert(host.fact("access") == epoch and host.principal() == "Agent" and not host.exists("news_exit"))
    assert(host.control(first) ~= row and host.diagnostic() == "" and host.record() == world and host.disk() == disk)
    click("worldmap_connect")
    assert(host.fact("connected") == 0 and host.principal() == "" and not host.exists(first) and host.disk() == disk)
    return nil
end

return {cases = cases, run = run}
