-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "10.20.30.41"
local finish = "highsecurity_proceed"
local records = "menuscreentext 0 7 " .. address
local logs = "menuscreentext 1 6 " .. address
local security = "menuscreentext 2 9 " .. address

local first = "highsecurity_systemtitle 0"
local status = "highsecurity_systemstatus 0"
local second = "highsecurity_systemstatus 1"
local grid = "cypherscreen_cypher"
local submit = "cypherscreen_proceed"
local control = "useridscreen_name"

local function cases(synthetic)
    local function add(name, pack, development)
        host.scenario(name, "en", pack or "", "", development or "", 12345, false)
    end
    add("default", "", synthetic and "checklist" or "")
    add("custom", "custom")
    if synthetic then
        for _, name in ipairs({"bad-menu", "empty", "voice", "adjust", "bad-adjust", "bad-status"}) do
            add(name, name)
        end
        add("blocked-landing", "signin")
        add("hold-sign-in", "hold-sign-in")
        add("unavailable-sign-in", "unavailable-sign-in")
        add("incompatible-child", "incompatible-child")
        add("redirect-child", "redirect-child")
        add("unavailable-child", "unavailable-child")
        add("decline-child", "decline-child")
        add("incompatible-review", "incompatible-review")
        add("alternate-child", "alternate-child", "checklist")
        add("incompatible-return", "incompatible-return")
        add("alternate-return", "alternate-return", "checklist")
        add("records-route", "records-route")
        add("retry")
        add("stale")
        add("reload", "", "shortcuts")
        add("welcome", "", "greeting")
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
end

local function setup(name, title)
    host.criminal_database(title, name == "empty" and 3 or 1, name == "empty" and 7 or 1)
    host.set("speed", 1)
    host.set("balance", 50000)
    host.save()
    host.reopen()
    if name == "default" then
        host.connect("127.0.0.1", "128.185.0.8")
        assert(host.login() and host.buy_software("password-breaker", 1))
        host.connect("127.0.0.1", "")
    end
end

local function dial(name, title, restoring)
    click("okbutton 0 0 127.0.0.1")
    host.advance(1100)
    click("linksscreen_link " .. host.link(address))
    for _ = 1, 18 do
        if not host.exists("dialler.number") then break end
        host.advance(110)
    end
    if name == "blocked-landing" then
        assert(host.modal() and host.contains(host.diagnostic(), "Cannot skip a required security challenge"))
        assert(host.fact("connected") == 0 and host.principal() == "" and host.fact("highSecurityHacks") == 0)
        assert(host.exists("linksscreen_link 0") and not host.exists(control) and not host.exists(finish))
        assert(host.sound_events("sounds/login.wav") == "")
        return false
    end
    assert(host.caption("messagescreen_maintitle") == title)
    if not restoring and (name == "default" or name == "custom" or name == "voice" or name == "bad-status"
                          or name == "adjust" or name == "bad-adjust") then
        host.advance(2000)
        host.capture(name .. "-welcome")
    end
    local before, progress = host.record(), host.security_progress()
    if name == "hold-sign-in" or name == "unavailable-sign-in" then
        local proceed = "messagescreen_click 1 " .. address
        local welcome, epoch = host.control(proceed), host.fact("access")
        click(proceed)
        if name == "unavailable-sign-in" then
            local diagnostic = host.diagnostic()
            assert(host.modal() and host.contains(diagnostic, "Unavailable remote sign-in operation"), diagnostic)
        else
            assert(not host.modal())
        end
        assert(host.control(proceed) == welcome and not host.exists(control) and not host.exists(finish))
        assert(host.record() == before and host.security_progress() == progress and host.fact("access") == epoch)
        assert(not host.has_identity() and host.principal() == "")
        return false
    end
    if name == "incompatible-review" then
        local proceed = "messagescreen_click 1 " .. address
        local control_id, epoch, disk = host.control(proceed), host.fact("access"), host.disk()
        click(proceed)
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, "requires the challenges collection"), diagnostic)
        assert(host.control(proceed) == control_id and not host.exists(finish) and not host.has_identity())
        assert(host.record() == before and host.security_progress() == progress and host.fact("access") == epoch)
        assert(host.disk() == disk and host.destination() == address)
        return false
    end
    if name == "welcome" then
        local epoch = host.fact("access")
        reload("routing")
        click("skip")
        assert(host.modal() and host.contains(host.diagnostic(), "Invalid remote view action"))
        host.dismiss()
        assert(host.record() == before and host.fact("access") == epoch)
        host.key("Space", false)
        assert(host.exists(finish) and host.principal() == "" and not host.exists(control))
    else
        click("messagescreen_click 1 " .. address)
    end
    if name == "voice" then
        assert(host.modal() and not host.exists(first) and host.exists("messagescreen_maintitle"))
        assert(not host.has_identity() and host.record() == before and host.security_progress() == progress)
        return false
    end
    assert(not host.exists("highsecurity_back") and not host.exists("cypherscreen_bypass"))
    if name == "empty" then
        assert(not host.exists(first) and host.principal() == "")
    else
        assert(host.caption(first) == "UserID / password verification")
        assert(host.caption("highsecurity_systemtitle 1") == "Elliptic-Curve Encryption Cypher")
        assert(host.caption(status) == (name == "custom" and "Ready é" or "Access denied"))
    end
    return true
end

local function denial(name)
    local prior, world = host.control(finish), host.record()
    click(finish)
    assert(not host.has_identity() and host.fact("highSecurityHacks") == 0)
    if name == "adjust" then
        assert(host.control(finish) ~= prior and host.challenge_level(0) == 7)
        assert(host.caption(status) == "Access granted" and host.caption(second) == "Access denied")
        return true
    end
    assert(host.control(finish) == prior and host.record() == world)
    assert(host.modal() == (name == "bad-adjust"))
    return name == "bad-adjust"
end

local function checklist()
    local world, epoch = host.record(), host.fact("access")
    assert(host.bounds(first, "x") == 30 and host.bounds(first, "y") == 140)
    assert(host.bounds(first, "w") == 300 and host.bounds(first, "h") == 25)
    assert(host.tooltip(first) ~= "" and host.tooltip(first) == host.tooltip(status))
    reload("replacement")
    assert(not host.exists(first) and not host.exists(status) and host.caption("review") == "Access denied")
    local row = host.control("review")
    click("missing")
    assert(host.contains(host.diagnostic(), "Unavailable security challenge") and host.control("review") == row)
    click("finish")
    assert(host.caption("review") == "Access denied" and host.principal() == "")
    for _, failure in ipairs({{"invalid", "Rejected layout"}, {"bad-source", "Challenge list requires"}}) do
        reload(failure[1])
        assert(host.modal() and host.contains(host.diagnostic(), failure[2]))
        assert(host.control("review") == row and not host.exists("partial"))
        host.dismiss()
    end
    reload("routing")
    click("review")
    assert(not host.exists(control) and host.control("review") ~= row)
    assert(host.record() == world and host.fact("access") == epoch and not host.has_identity())
end

local function start_password(name, preview)
    if preview then checklist() end
    local task
    if name == "default" then
        local id = host.run_software("Password_Breaker", 1)
        assert(id > 0)
        task = "passwordbreaker " .. id
        host.advance(1)
        assert(not host.exists(task))
    end
    click(preview and "missing" or first)
    if task then
        assert(host.exists(task))
        host.remove_task("Password_Breaker")
        host.advance(1)
    end
end

local function fill(id, value)
    click(id)
    host.key("Escape", false)
    host.text_input(value)
end

local function password(name, preview)
    start_password(name, preview)
    if name == "default" or name == "custom" or name == "bad-status" then host.capture(name .. "-userid") end
    fill(control, "readonly")
    fill("useridscreen_code", "wrong")
    click("useridscreen_proceed")
    assert(host.exists(control) and not host.has_identity())
    fill("useridscreen_code", "ro")
    local before, progress = host.record(), host.security_progress()
    click("useridscreen_proceed")
    if name == "bad-status" then
        assert(host.modal() and host.exists(control) and not host.exists("highsecurity_maintitle"))
        assert(host.record() == before and host.security_progress() == progress and not host.has_identity())
        return false
    end
    assert(host.has_identity() and host.principal() == "" and host.challenge_level(0) == 4)
    if preview then
        local returned, epoch = host.record(), host.fact("access")
        assert(host.caption("review") == "Access granted")
        reload("original")
        assert(not host.exists("review") and host.caption(status) == "Access granted")
        assert(host.record() == returned and host.fact("access") == epoch)
        assert(host.has_identity() and host.principal() == "")
    end
    return true
end

local function cypher(name, preview)
    click(second)
    local old = host.control(grid)
    assert(host.unlocked() == 420)
    local capture = name == "default" or name == "custom"
    if capture then host.capture(name .. "-cypher-unlocked") end
    if name == "alternate-child" then
        local before, epoch = host.record(), host.fact("access")
        reload("routing")
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, "The requested view is no longer registered"), diagnostic)
        assert(host.control(grid) == old and host.unlocked() == 420)
        assert(host.record() == before and host.fact("access") == epoch and host.has_identity())
        host.dismiss()
        host.manifest("original")
    end
    click(grid)
    assert(host.unlocked() == 420)
    click(submit)
    assert(host.control(grid) == old and host.principal() == "")
    host.lock_cells(420)
    if capture then host.capture(name .. "-cypher") end
    click(submit)
    assert(not host.exists(grid) and host.challenge_level(1) == 1 and host.principal() == "")
    if name == "default" then
        click("highsecurity_systemtitle 1")
        assert(host.unlocked() == 420 and host.control(grid) ~= old and host.challenge_level(1) == 1)
        host.lock_cells(420)
        if preview then
            local before, epoch = host.record(), host.fact("access")
            reload("routing")
            assert(host.unlocked() == 0 and not host.modal())
            click(submit)
            assert(host.exists(grid) and host.record() == before and host.fact("access") == epoch)
            reload("bad-source")
            assert(host.modal() and host.contains(host.diagnostic(), "Cypher cannot request"))
            host.dismiss()
            click(grid)
            assert(host.exists(finish) and not host.exists("review") and not host.exists(grid))
            host.manifest("original")
        else
            click(submit)
        end
    end
    if capture then host.capture(name .. "-parent") end
end

local function check_return(name)
    click(second)
    host.lock_cells(420)
    local child, before, epoch = host.control(grid), host.record(), host.fact("access")
    local disk = host.disk()

    local collision = "highsecurity_maintitle"
    local alternate = name == "alternate-return"
    if alternate then host.reserve(collision) end
    local function rejected_return()
        click(submit)
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.control(grid) == child and host.unlocked() == 0, diagnostic)
        assert(host.has_identity() and host.principal() == "" and host.challenge_level(1) == 10)
        assert(host.fact("access") == epoch and host.record() == before and host.disk() == disk)
        return diagnostic
    end
    local diagnostic = rejected_return()
    if not alternate then
        assert(host.contains(diagnostic, "requires the challenges collection"), diagnostic)
        host.dismiss()
        rejected_return()
        return
    end

    host.dismiss()
    host.release(collision)
    click(submit)
    assert(not host.exists(grid) and host.challenge_level(1) == 1 and host.principal() == "", host.diagnostic())
    assert(host.has_identity() and host.disk() == disk)
    local parent, accepted = host.control(finish), host.record()
    reload("routing")
    diagnostic = host.diagnostic()
    assert(host.modal() and host.contains(diagnostic, "The requested view is no longer registered"), diagnostic)
    assert(host.control(finish) == parent and host.record() == accepted and host.disk() == disk)
    host.dismiss()
    host.manifest("original")
end

local function search(shortcut)
    local prior = host.control(records)
    if shortcut then host.key("Space", false) else click(records) end
    assert(host.exists("name 0 0") and not host.exists(records), host.diagnostic())
    click("Cancel 4 -1")
    host.tick(1000)
    assert(host.control(records) ~= prior and not host.exists("name 0 0"))
end

local function permissions(custom)
    local row = host.control(security)
    click(security)
    assert(host.control(security) == row and not host.exists("securityscreen_close") and not host.modal())
    click(logs)
    assert(not host.modal() and host.exists("logscreen_close") == custom)
    if custom then
        click("logscreen_close")
        host.tick(1000)
        assert(host.control(security) ~= row)
    end
    search(false)
end

local function devices()
    click(security)
    assert(host.caption("securityscreen_systemtitle 0") == "Proxy")
    assert(host.caption("securityscreen_systemlevel 0") == "level 3")
    assert(host.caption("securityscreen_systemtitle 1") == "Monitor")
    assert(host.caption("securityscreen_systemlevel 1") == "level 7")
    host.capture("security-settings")
    click("securityscreen_close")
    assert(host.exists(security) and not host.exists("securityscreen_close"))
end

local function replace()
    local prior = host.control(records)
    reload("routing")
    local updated = host.control(records)
    assert(updated ~= prior)
    reload("invalid")
    assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
    assert(host.control(records) == updated and not host.exists("partial"))
    host.dismiss()
    search(true)
    search(true)
    reload("original")
    host.key("Space", false)
    assert(host.exists(records) and not host.exists("name 0 0") and not host.modal())
end

local function check_rows()
    for index, row in ipairs({records, logs, security}) do
        host.tick(332)
        assert(host.bounds(row, "x") < 140)
        host.tick(1)
        assert(host.bounds(row, "x") == 140 and host.bounds(row, "y") == 125 + (index - 1) * 30)
        assert(host.tooltip(row) == "")
    end
    assert(host.caption(records) == "Search Records" and host.caption(logs) == "View Logs")
    assert(host.caption(security) == "Security")
end

local function title_for(name)
    return name == "custom" and "Lua Criminal Store" or "Global Criminal Database"
end

local function run(name, synthetic)
    local title = title_for(name)
    setup(name, title)
    if not dial(name, title, false) then return nil end
    if name == "redirect-child" then
        local before, progress = host.record(), host.security_progress()
        click(first)
        assert(host.exists(grid) and not host.exists(control) and not host.modal())
        assert(host.record() == before and host.security_progress() == progress and not host.has_identity())
        return nil
    end
    if name == "unavailable-child" or name == "decline-child" then
        local parent, before, epoch = host.control(finish), host.record(), host.fact("access")
        click(first)
        if name == "unavailable-child" then
            local diagnostic = host.diagnostic()
            assert(host.modal() and host.contains(diagnostic, "Unavailable high-security child adapter"), diagnostic)
        else
            assert(not host.modal())
        end
        assert(host.control(finish) == parent and not host.exists(control) and not host.exists(grid))
        assert(host.record() == before and host.fact("access") == epoch)
        return nil
    end
    if name == "incompatible-child" then
        local parent, before, epoch = host.control(finish), host.record(), host.fact("access")
        click(first)
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, "High-security child operation does not match its adapter"), diagnostic)
        assert(host.control(finish) == parent and not host.exists(control) and not host.has_identity())
        assert(host.record() == before and host.fact("access") == epoch)
        return nil
    end
    local empty = name == "empty"
    if not empty then
        local preview = name == "default" and synthetic
        if denial(name) or not password(name, preview) then return nil end
        if name == "incompatible-return" or name == "alternate-return" then
            check_return(name)
            return nil
        end
        cypher(name, preview)
    end
    local world, epoch, original = host.record(), host.fact("access"), host.control(finish)
    assert(host.fact("highSecurityHacks") == 0)
    local disk = host.disk()
    if name == "retry" then host.reserve(security) end
    click(finish)
    if name == "bad-menu" or name == "retry" then
        assert(host.modal() and host.control(finish) == original and not host.exists("menuscreen_maintitle"))
        assert(host.record() == world and host.principal() == "" and host.fact("access") == epoch)
        assert(host.disk() == disk and not host.exists(records))
        if name == "bad-menu" then return nil end
        host.dismiss()
        host.release(security)
        click(finish)
    end
    assert(host.principal() == (name == "custom" and "Lua Verified" or "Valid"))
    assert(host.fact("security") == (empty and 1 or name == "custom" and 2 or 4))
    assert(host.fact("highSecurityHacks") == 1 and not host.exists(finish))
    if not empty then assert(host.challenge_level(0) == 10 and host.challenge_level(1) == 10) end
    assert(host.caption("menuscreen_maintitle") == title and host.caption("menuscreen_subtitle") == "Main Menu")
    if name == "default" or name == "custom" then
        host.tick(1200)
        host.capture(name .. "-menu")
    else
        check_rows()
    end
    world, epoch = host.record(), host.fact("access")
    if name == "stale" then
        host.connect("127.0.0.1", "")
        assert(host.fact("access") > epoch and host.principal() == "")
        world, epoch = host.record(), host.fact("access")
        host.activate(records)
        host.tick(1)
        assert(not host.exists("name 0 0") and not host.modal())
    elseif name == "reload" then
        replace()
    elseif name == "records-route" then
        search(false)
    elseif empty then
        devices()
    elseif name == "default" or name == "custom" then
        permissions(name == "custom")
    end
    assert(host.record() == world and host.fact("access") == epoch and host.disk() == disk)
    if name == "default" or name == "custom" then
        click("worldmap_connect")
        assert(host.fact("connected") == 0 and host.diagnostic() == "")
        host.checkpoint()
    end
    return nil
end

local function resume(name)
    assert(not host.has_identity() and host.fact("connected") == 0 and host.fact("highSecurityHacks") == 1)
    assert(host.record() == host.expected())
    assert(dial(name, title_for(name), true))
    assert(host.challenge_level(0) == 10 and host.challenge_level(1) == 10)
    return nil
end

return {cases = cases, run = run, resume = resume}
