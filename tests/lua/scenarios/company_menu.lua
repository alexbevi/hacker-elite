-- SPDX-License-Identifier: GPL-3.0-or-later
local address = "192.2.1.1"
local title = "Example {Labs}"
local secret = "fixture-password"

local function cases()
    local function add(name, pack)
        host.scenario(name, "en", "companies", "ordinary-administrators", pack or "", 12345, false)
    end
    add("admin")
    add("limited")
    add("admin-stale")
    add("menu-stale")
    add("menu-reload", "shortcuts")
    add("menu-missing", "signin")
    add("userid-missing", "shop")
    for _, name in ipairs({"custom-denial", "bad-menu", "admin-denied", "admin-bad-menu",
                            "admin-logs-denied", "admin-bad-logs"}) do
        add(name, name)
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function row(index, page)
    return "menuscreentext " .. index .. " " .. page .. " " .. address
end

local files, records, links, admin = row(0, 2), row(1, 4), row(2, 6), row(3, 7)
local logs, security, exit = row(0, 3), row(1, 5), row(3, 1)

local function check_menu(subtitle, pages)
    assert(host.caption("menuscreen_maintitle") == title and host.caption("menuscreen_subtitle") == subtitle)
    for index, page in ipairs(pages) do
        local id = row(index - 1, page)
        host.advance(249)
        assert(host.bounds(id, "x") < 140, id)
        host.advance(1)
        assert(host.bounds(id, "x") == 140 and host.bounds(id, "y") == 125 + (index - 1) * 30, id)
    end
end

local function login(name)
    host.company_world(address)
    host.save()
    host.reopen()
    click("okbutton 0 0 127.0.0.1")
    host.tick(1000)
    click("linksscreen_link " .. host.link(address))
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    if name == "userid-missing" then
        assert(host.modal() and host.contains(host.diagnostic(), "no longer registered"))
        assert(host.fact("connected") == 0 and host.principal() == "")
        assert(host.exists("linksscreen_link 0") and not host.exists("useridscreen_name"))
        return false
    end
    host.tick(1000)
    assert(host.destination() == address and host.principal() == "")
    assert(host.caption("useridscreen_maintitle") == title and host.caption("useridscreen_subtitle") == "Log in")
    local limited = name == "limited"
    click("useridscreen_name")
    host.text_input(limited and "limited" or "admin")
    click("useridscreen_code")
    host.text_input(limited and "limited-code" or secret)
    local user, epoch = host.control("useridscreen_name"), host.fact("access")
    click("useridscreen_proceed")
    if name == "bad-menu" or name == "menu-missing" then
        if name == "menu-missing" then assert(host.contains(host.diagnostic(), "no longer registered")) end
        assert(host.modal() and host.principal() == "" and host.fact("access") == epoch)
        assert(host.control("useridscreen_name") == user and not host.exists(files))
        return false
    end
    assert(host.principal() == (limited and "limited" or "admin"))
    assert(not host.exists(row(4, 8)))
    check_menu("Internal Services Main Menu", {2, 4, 6, 7})
    return true
end

local function rejected(id, failure)
    local button, world, epoch = host.control(id), host.record(), host.fact("access")
    click(id)
    assert(host.control(id) == button and host.modal() == failure)
    assert(host.record() == world and host.fact("access") == epoch)
end

local function stale(id, child)
    local epoch = host.fact("access")
    assert(host.authenticate("admin", secret) and host.fact("access") > epoch)
    local world = host.record()
    host.activate(id)
    host.tick(1)
    assert(not host.exists(child) and host.record() == world and not host.modal())
end

local function visit_admin(name)
    local main = host.control(admin)
    click(admin)
    check_menu("Admin menu", {3, 5, 8, 1})
    assert(not host.exists(admin) and host.caption(logs) == "View logs")
    if name == "admin-stale" then return stale(logs, "logscreen_close") end
    local first = host.control(logs)
    click(security)
    assert(not host.exists(logs) and host.caption("securityscreen_systemtitle 0") == "Monitor")
    assert(host.caption("securityscreen_systemlevel 0") == "level 1")
    assert(host.caption("securityscreen_systemstatus 0") == "Enabled")
    click("securityscreen_close")
    host.tick(1000)
    assert(not host.exists("securityscreen_systemlevel 0") and host.control(logs) ~= first)
    assert(host.caption("menuscreen_subtitle") == "Admin menu")
    if name == "admin-logs-denied" or name == "admin-bad-logs" then
        return rejected(logs, name == "admin-bad-logs")
    end
    for turn = 1, 2 do
        click(logs)
        assert(not host.exists(logs) and host.caption("logscreen_maintitle") == title)
        assert(host.caption("logscreen_subtitle") == "Access Logs")
        if turn == 1 then click("logscreen_close") else host.key("Escape", false) end
        host.tick(1000)
        assert(host.caption("menuscreen_subtitle") == "Admin menu")
    end
    click(exit)
    host.tick(1000)
    assert(host.control(admin) ~= main and host.caption("menuscreen_subtitle") == "Internal Services Main Menu")
    assert(host.diagnostic() == "")
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
end

local function replace_menus()
    reload("routing")
    host.key("Space", false)
    local original = host.control(logs)
    host.key("Space", false)
    assert(host.control(logs) == original, "Main menu reload changed the submenu")
    reload("routing")
    local current = host.control(logs)
    assert(current ~= original)
    reload("missing")
    assert(host.modal() and host.contains(host.diagnostic(), "no longer registered"))
    assert(host.control(logs) == current)
    host.dismiss()
    reload("invalid")
    assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
    assert(host.control(logs) == current and not host.exists("partial"))
    host.dismiss()
    host.key("Space", false)
    assert(host.exists("logscreen_close"))
    host.key("Escape", false)
    assert(host.exists(logs))
    host.key("Escape", false)
    assert(host.exists(admin))
    host.key("Space", false)
    assert(host.exists(logs) and host.diagnostic() == "")
    host.key("Escape", false)
    reload("replacement")
    click("audit")
    assert(host.exists("audit") and not host.exists("logscreen_close"))
    assert(host.modal() and host.contains(host.diagnostic(), "Unavailable menu operation"))
end

local function run(name)
    if not login(name) then return nil end
    local disk, world, epoch = host.disk(), host.record(), host.fact("access")
    if name == "admin" then
        click(links)
        assert(host.exists("linksscreen_close") and not host.exists(links), host.diagnostic())
        click("linksscreen_close")
        host.tick(1100)
        assert(host.exists(links) and not host.exists("linksscreen_close"))
    end
    if name == "limited" or name == "custom-denial" then
        assert(not host.permitted("files.list"))
        rejected(files, false)
        assert(not host.exists("fileserverscreen_file 0"))
        if name == "limited" then
            rejected(records, false)
            rejected(links, false)
            assert(not host.exists("recordscreen_subtitle") and not host.exists("linksscreen_close"))
        end
    elseif name == "admin-denied" or name == "admin-bad-menu" then
        rejected(admin, name == "admin-bad-menu")
    elseif name == "menu-reload" then
        replace_menus()
    elseif name == "menu-stale" then
        stale(admin, logs)
    else
        visit_admin(name)
    end
    if name ~= "admin-stale" and name ~= "menu-stale" then
        assert(host.record() == world and host.fact("access") == epoch)
    end
    assert(host.disk() == disk)
    return nil
end

return {cases = cases, run = run}
