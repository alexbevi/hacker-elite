-- SPDX-License-Identifier: GPL-3.0-or-later
local sites = {
    {
        name = "academic",
        original = {address = "443.65.765.2", title = "International Academic Database"},
        custom = {address = "77.8.9.10", title = "Lua Academic Store"},
    },
    {
        name = "social",
        original = {address = "653.76.235.432", title = "Social Security Database"},
        custom = {address = "77.8.9.11", title = "Social Security Database"},
    },
}
local modes = {"admin", "readonly", "writer", "custom-access", "stale", "failed-menu", "failed-search", "reload", "child-logs", "child-denied"}
local overlays = {
    ["custom-access"] = "readonly", ["failed-menu"] = "failed-menu", ["failed-search"] = "failed-search",
    ["child-logs"] = "child-logs", ["child-denied"] = "child-denied",
}

local function custom_world(mode)
    return mode == "admin" or mode == "reload"
end

local function cases()
    for _, site in ipairs(sites) do
        for _, mode in ipairs(modes) do
            local world = custom_world(mode) and "world-custom" or "world"
            host.scenario(site.name .. "-" .. mode, "en", world, overlays[mode] or "",
                          mode == "reload" and "shortcuts" or "", 12345, false)
        end
    end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function login(site, mode)
    local address = site.address
    local user, code = "admin", "code"
    if mode == "readonly" or mode == "custom-access" then user, code = "readonly", "ro" end
    if mode == "writer" or mode == "child-denied" then user, code = "readwrite", "rw" end
    host.population(address)
    host.remember(address, user, code)
    host.set("speed", 1)
    host.save()
    host.reopen()
    click("okbutton 0 0 127.0.0.1")
    host.tick(1000)
    click("linksscreen_link " .. host.link(address))
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    assert(host.caption("messagescreen_maintitle") == site.title)
    local start = "messagescreen_click 1 " .. address
    assert(host.bounds(start, "x") == 280 and host.bounds(start, "w") == 80)
    click(start)
    click("useridscreen_code 0")
    host.tick(5000)
    local form, epoch = host.control("useridscreen_name"), host.fact("access")
    click("useridscreen_proceed")
    if mode == "failed-menu" then
        assert(host.modal() and host.control("useridscreen_name") == form)
        assert(host.fact("access") == epoch and host.principal() == "" and not host.exists("menuscreen_maintitle"))
        return false
    end
    assert(host.principal() == user and host.caption("menuscreen_maintitle") == site.title)
    assert(host.caption("menuscreen_subtitle") == "Main Menu")
    return true
end

local search, cancel, close = "name 0 0", "Cancel 2 -1", "logscreen_close"

local function visit(row, child, back, shortcut)
    local original = host.control(row)
    if shortcut then host.key("Space", false) else click(row) end
    assert(host.exists(child) and not host.exists(row), host.diagnostic())
    click(back)
    host.tick(1000)
    assert(not host.exists(child) and host.control(row) ~= original)
end

local function reject(row, failure)
    local original = host.control(row)
    click(row)
    assert(host.modal() == failure and host.control(row) == original)
    assert(not host.exists(search) and not host.exists(close))
end

local function replace(site, records, logs)
    local original = host.control(records)
    host.manifest("routing")
    host.key("F5", false)
    local updated = host.control(records)
    assert(updated ~= original)
    host.manifest("invalid")
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
    assert(host.control(records) == updated and not host.exists("partial"))
    host.dismiss()
    for _ = 1, 2 do
        if site.name == "academic" then visit(records, search, cancel, true)
        else visit(logs, close, close, true) end
    end
    host.manifest("original")
    host.key("F5", false)
    host.key("Space", false)
    assert(host.exists(records) and not host.exists(search) and not host.exists(close) and not host.modal())
end

local function exercise(site, mode)
    local target = custom_world(mode) and site.custom or site.original
    if not login(target, mode) then return nil end
    local records = "menuscreentext 0 5 " .. target.address
    local logs = "menuscreentext 1 4 " .. target.address
    for index, id in ipairs({records, logs}) do
        host.advance(499)
        assert(host.bounds(id, "x") < 140)
        host.advance(1)
        assert(host.bounds(id, "x") == 140 and host.bounds(id, "y") == 125 + (index - 1) * 30)
        assert(host.tooltip(id) == "")
    end
    assert(host.caption(records) == "Search Records" and host.caption(logs) == "View Logs")
    local world, disk, epoch = host.record(), host.disk(), host.fact("access")
    if mode == "admin" then
        host.capture(site.name .. "-menu")
        visit(records, search, cancel)
        visit(logs, close, close)
    elseif mode == "child-logs" then
        visit(records, close, close)
        assert(not host.exists(search))
    elseif mode == "child-denied" then
        reject(records, true)
        local diagnostic = host.diagnostic()
        assert(host.contains(diagnostic, "Unsupported remote menu child"), diagnostic)
    elseif mode == "readonly" then
        reject(records, false)
        reject(logs, false)
    elseif mode == "writer" or mode == "custom-access" then
        visit(records, search, cancel)
        reject(logs, false)
    elseif mode == "failed-search" then
        reject(records, true)
    elseif mode == "reload" then
        replace(site, records, logs)
    elseif mode == "stale" then
        assert(host.authenticate("readonly", "ro") and host.fact("access") > epoch)
        world, epoch = host.record(), host.fact("access")
        host.activate(records)
        host.tick(1)
        assert(not host.exists(search) and not host.modal())
    end
    assert(host.fact("access") == epoch and host.record() == world and host.disk() == disk)
    return nil
end

local function run(name)
    for _, site in ipairs(sites) do
        for _, mode in ipairs(modes) do
            if name == site.name .. "-" .. mode then return exercise(site, mode) end
        end
    end
    error("Unknown database scenario")
end

return {cases = cases, run = run}
