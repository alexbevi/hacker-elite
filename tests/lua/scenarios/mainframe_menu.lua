-- SPDX-License-Identifier: GPL-3.0-or-later
local finish = "highsecurity_proceed"
local levels = {admin = 1, operator = 2, reader = 3, limited = 4}

local function cases()
    for _, name in ipairs({"admin", "operator", "reader", "limited", "retry", "stale", "reload"}) do
        host.scenario(name, "en", "", "", name == "reload" and "shortcuts" or "", 12345, false)
    end
    host.scenario("direct-files", "en", "high-security-files", "", "", 12345, false)
    host.scenario("files-denied", "en", "high-security-files", "", "", 12345, false)
    host.scenario("invalid-landing", "en", "high-security-incompatible", "", "", 12345, false)
    host.scenario("invalid-entry", "en", "high-security-bad-entry", "", "", 12345, false)
    host.scenario("legacy-entry", "en", "legacy-challenge-entry", "", "", 12345, false)
    host.scenario("cross-site-entry", "en", "cross-site-challenge-entry", "", "", 12345, false)
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function dial(level, rejected)
    local address = host.mainframe(level)
    host.set("speed", 1)
    host.save()
    host.reopen()
    host.plan_route("10.20.30.40", address)
    click("worldmap_smallmap")
    local origin, epoch, disk = host.destination(), host.fact("access"), host.disk()
    host.sound_events("sounds/login.wav")
    click("worldmap_connect")
    for _ = 1, 50 do
        if host.exists(finish) or host.modal() then break end
        host.tick(110)
    end
    host.set("speed", 0)
    if rejected then
        local diagnostic = host.diagnostic()
        assert(host.modal() and host.contains(diagnostic, rejected), diagnostic)
        assert(host.destination() == origin and host.fact("connected") == 0 and host.fact("access") == epoch)
        assert(not host.exists(finish) and host.principal() == "" and host.disk() == disk)
        assert(host.sound_events("sounds/login.wav") == "")
        return nil
    end
    assert(host.destination() == address and host.exists(finish), host.diagnostic())
    assert(host.principal() == "" and host.challenge_level(0) == level and host.challenge_level(1) == 1)
    return address
end

local function proceed(level, collision)
    local control, before, epoch = host.control(finish), host.record(), host.fact("access")
    if collision then
        host.reserve(collision)
        click(finish)
        assert(host.modal() and host.control(finish) == control and not host.exists("menuscreen_maintitle"))
        assert(host.principal() == "" and host.fact("access") == epoch and host.record() == before)
        host.dismiss()
        host.release(collision)
    end
    click(finish)
    assert(host.principal() == "Valid" and host.fact("security") == level, host.diagnostic())
    assert(host.fact("highSecurityHacks") == 1 and not host.exists(finish))
    assert(host.challenge_level(0) == 10 and host.challenge_level(1) == 10)
    host.tick(1200)
end

local function visit_files(address, files, shortcut)
    local previous = host.control(files)
    local count = host.log_count()
    if shortcut then host.key("Space", false) else click(files) end
    assert(host.caption("fileserverscreen_maintitle") == "Fixture Company")
    click("fileserverscreen_click 3 " .. address)
    host.tick(1200)
    assert(host.control(files) ~= previous and not host.exists("fileserverscreen_maintitle"))
    assert(host.log_count() == count + 1 and host.last_log() == "Accessed fileserver")
end

local function visit_services(address, logs, console)
    local before, count = host.record(), host.log_count()
    click(logs)
    assert(host.caption("logscreen_maintitle") == "Fixture Company")
    assert(host.log_snapshot("view") == host.log_snapshot(address))
    click("logscreen_close")
    host.tick(1200)
    assert(host.record() == before)
    click(console)
    click("console_typehere")
    host.text_input("exit")
    host.key("Return", false)
    for _ = 1, 10 do host.tick(1001) end
    assert(host.exists(console) and not host.exists("console_typehere"))
    assert(host.log_count() == count + 1 and host.last_log() == "Accessed console")
end

local function denied(id)
    local prior, before = host.control(id), host.record()
    click(id)
    host.tick(1)
    assert(host.control(id) == prior and host.record() == before and not host.modal())
end

local function reload(address, files)
    local prior = host.control(files)
    host.manifest("routing")
    host.key("F5", false)
    local accepted = host.control(files)
    assert(accepted ~= prior)
    host.manifest("invalid")
    host.key("F5", false)
    assert(host.modal() and host.control(files) == accepted and not host.exists("partial"))
    host.dismiss()
    visit_files(address, files, true)
    visit_files(address, files, true)
    local before = host.record()
    host.manifest("original")
    host.key("F5", false)
    host.key("Space", false)
    assert(host.exists(files) and not host.modal() and host.record() == before)
end

local function run(name)
    local level = name == "files-denied" and 4 or levels[name] or 1
    local rejection = ({
        ["invalid-entry"] = "requires the challenges collection",
        ["cross-site-entry"] = "Unsupported connection landing for mainframe",
    })[name]
    local address = dial(level, rejection)
    if not address then return nil end
    local disk = host.disk()
    local files = "menuscreentext 0 4 " .. address
    if name == "files-denied" or name == "invalid-landing" then
        local control, before, epoch = host.control(finish), host.record(), host.fact("access")
        click(finish)
        local diagnostic = host.diagnostic()
        local expected = name == "files-denied" and "File server requires current remote access" or "Unsupported high-security landing"
        assert(host.modal() and host.contains(diagnostic, expected), diagnostic)
        assert(host.control(finish) == control and host.principal() == "" and host.fact("access") == epoch)
        assert(host.challenge_level(0) == level and host.challenge_level(1) == 1 and host.fact("highSecurityHacks") == 0)
        assert(host.record() == before and host.disk() == disk)
        return nil
    end
    if name == "direct-files" then
        proceed(level, "fileserverscreen_maintitle")
        assert(host.caption("fileserverscreen_maintitle") == "Fixture Company" and not host.exists(files))
        local completed = host.record()
        click("fileserverscreen_click 3 " .. address)
        host.tick(1200)
        assert(host.exists(files) and host.principal() == "Valid" and host.record() == completed)
        assert(host.disk() == disk)
        return nil
    end
    proceed(level, name == "retry" and "menuscreen_subtitle" or nil)
    local logs = "menuscreentext 1 5 " .. address
    local console = "menuscreentext 2 6 " .. address
    assert(host.caption("menuscreen_maintitle") == "Fixture Company")
    assert(host.caption("menuscreen_subtitle") == "Central Mainframe Main Menu")
    assert(host.caption(files) == " File Server" and host.caption(logs) == "View logs")
    assert(host.caption(console) == "Console" and not host.permitted("records.read"))
    assert(host.permitted("files.list") == (level <= 3))
    assert(host.permitted("logs.read") == (level == 1) and host.permitted("console.open") == (level == 1))
    if levels[name] then host.capture(name .. "-entry-menu") end
    local epoch = host.fact("access")
    if name == "stale" then
        host.connect("127.0.0.1", "")
        assert(host.principal() == "" and host.fact("access") > epoch)
        epoch = host.fact("access")
        local before = host.record()
        host.activate(files)
        host.tick(1)
        assert(not host.exists("fileserverscreen_maintitle") and not host.modal() and host.record() == before)
    elseif name == "reload" then
        reload(address, files)
    else
        if level <= 3 then
            visit_files(address, files, false)
        else
            denied(files)
        end
        if level == 1 then
            visit_services(address, logs, console)
        else
            denied(logs)
            denied(console)
        end
    end
    assert(host.fact("access") == epoch, "epoch")
    assert(host.disk() == disk, "disk")
    return nil
end

return {cases = cases, run = run}
