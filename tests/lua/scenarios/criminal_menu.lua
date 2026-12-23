-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "10.20.30.41"
local finish = "highsecurity_proceed"
local records = "menuscreentext 0 7 " .. address
local logs = "menuscreentext 1 6 " .. address
local security = "menuscreentext 2 9 " .. address

local function cases()
    local function add(name, pack, development)
        host.scenario(name, "en", pack or "", "", development or "", 12345, false)
    end
    add("default")
    add("blocked-landing", "signin")
    add("custom", "custom")
    add("bad-menu", "bad-menu")
    add("empty", "empty")
    add("retry")
    add("stale")
    add("reload", "", "shortcuts")
    add("welcome", "", "greeting")
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function dial(name)
    local title = name == "custom" and "Lua Criminal Store" or "Global Criminal Database"
    host.criminal_database(title, name == "empty" and 3 or 1, name == "empty" and 7 or 1)
    host.set("speed", 1)
    host.save()
    host.reopen()
    click("okbutton 0 0 127.0.0.1")
    host.tick(1100)
    click("linksscreen_link " .. host.link(address))
    for _ = 1, 18 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    if name == "blocked-landing" then
        assert(host.modal() and host.contains(host.diagnostic(), "Cannot skip a required security challenge"))
        assert(host.fact("connected") == 0 and host.principal() == "" and host.fact("highSecurityHacks") == 0)
        assert(host.exists("linksscreen_link 0") and not host.exists("useridscreen_name") and not host.exists(finish))
        assert(host.sound_events("sounds/login.wav") == "")
        return nil
    end
    assert(host.caption("messagescreen_maintitle") == title)
    if name == "welcome" then
        local before, epoch = host.record(), host.fact("access")
        host.manifest("routing")
        host.key("F5", false)
        click("skip")
        assert(host.modal() and host.contains(host.diagnostic(), "Invalid remote view action"))
        host.dismiss()
        assert(host.record() == before and host.fact("access") == epoch)
        host.key("Space", false)
        assert(host.exists(finish) and host.principal() == "" and not host.exists("useridscreen_name"))
    else
        click("messagescreen_click 1 " .. address)
    end
    return title
end

local function challenges()
    click("highsecurity_systemtitle 0")
    click("useridscreen_name")
    host.key("Escape", false)
    host.text_input("readonly")
    click("useridscreen_code")
    host.key("Escape", false)
    host.text_input("ro")
    click("useridscreen_proceed")
    assert(host.principal() == "" and host.challenge_level(0) == 4)
    click("highsecurity_systemstatus 1")
    assert(host.unlocked() == 420)
    host.lock_cells(420)
    click("cypherscreen_proceed")
    assert(host.challenge_level(1) == 1 and host.principal() == "")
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
    host.manifest("routing")
    host.key("F5", false)
    local updated = host.control(records)
    assert(updated ~= prior)
    host.manifest("invalid")
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
    assert(host.control(records) == updated and not host.exists("partial"))
    host.dismiss()
    search(true)
    search(true)
    host.manifest("original")
    host.key("F5", false)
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

local function run(name)
    local title = dial(name)
    if not title then return nil end
    local empty = name == "empty"
    if empty then
        assert(not host.exists("highsecurity_systemtitle 0") and host.principal() == "")
    else
        challenges()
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
    elseif empty then
        devices()
    elseif name == "default" or name == "custom" then
        permissions(name == "custom")
    end
    assert(host.record() == world and host.fact("access") == epoch and host.disk() == disk)
    return nil
end

return {cases = cases, run = run}
