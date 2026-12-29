-- SPDX-License-Identifier: GPL-3.0-or-later
local market = "10.20.30.51"
local quotes = "menuscreentext 0 7 " .. market
local admin = "menuscreentext 1 8 " .. market
local logs = "menuscreentext 0 10 " .. market
local back = "menuscreentext 1 5 " .. market
local close = "logscreen_close"
local secret = "fixture-market-code"

local function cases()
    local function add(name, pack, preview)
        host.scenario(name, "en", pack or "", "", preview or "", 12345, false)
    end
    add("operator")
    add("redirect-operator", "market-child-administration")
    add("redirect-guest", "market-child-administration")
    add("hide-quotes", "market-child-hide-quotes")
    add("forge-administration", "market-child-forge-administration")
    add("return-denied", "market-return-administration")
    add("guest")
    add("restricted-guest", "stock-restricted")
    add("restricted-operator", "stock-restricted")
    add("main-stale")
    add("admin-stale")
    add("reload", "", "shortcuts")
    for _, name in ipairs({"bad-market", "bad-admin", "bad-logs"}) do add(name, name) end
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function login(name, guest)
    host.stock_market(market)
    host.set("speed", 1)
    host.save()
    host.reopen()
    click("okbutton 0 0 127.0.0.1")
    host.tick(1100)
    click("linksscreen_link " .. host.link(market))
    for _ = 1, 18 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    click("messagescreen_click 1 " .. market)
    host.tick(1100)
    click("menuscreentext 0 4 " .. market)
    click("useridscreen_name")
    host.text_input(guest and "guest" or "operator")
    click("useridscreen_code")
    host.text_input(guest and "guest" or secret)
    local input, epoch = host.control("useridscreen_name"), host.fact("access")
    click("useridscreen_proceed")
    if name == "bad-market" then
        assert(host.modal() and host.control("useridscreen_name") == input and not host.exists(quotes))
        assert(host.fact("access") == epoch and host.principal() == "")
        return false
    end
    assert(host.principal() == (guest and "guest" or "operator"), host.diagnostic())
    assert(host.fact("security") == (guest and 10 or 1))
    host.tick(1100)
    assert(host.caption("menuscreen_subtitle") == "Market services")
    return true
end

local function rejected(row, child, failed)
    local before = host.control(row)
    click(row)
    assert(host.modal() == failed and not host.exists(child) and host.control(row) == before)
end

local function browse(restricted)
    assert(not host.permitted("host.admin"))
    rejected(admin, logs, false)
    if restricted then
        assert(not host.permitted("stocks.browse"))
        return rejected(quotes, "stock_market_row 0", false)
    end
    click(quotes)
    assert(host.exists("stock_market_row 0") and not host.exists(quotes), host.diagnostic())
    click("stock_market_back")
    host.tick(1000)
    assert(host.caption(quotes) == "Browse quotes" and not host.exists("stock_market_row 0"))
end

local function administration(name)
    click(admin)
    host.tick(1100)
    assert(host.caption("menuscreen_subtitle") == "Market administration")
    assert(not host.exists("menuscreentext 0 9 " .. market) and not host.exists(admin))
    if name == "operator" then host.capture("operator-entry-admin") end
    if name == "bad-logs" then return rejected(logs, close, true) end
    if name == "restricted-operator" then
        assert(not host.permitted("logs.read"))
        rejected(logs, close, false)
    else
        local bank = host.log_snapshot(market)
        assert(host.log_count() > 0)
        click(logs)
        assert(host.log_snapshot("view") == bank and not host.exists(logs), host.diagnostic())
        assert(host.caption("logscreen_maintitle") == "Fixture Stock Market")
        assert(host.caption("logscreen_subtitle") == "Access Logs")
        click(close)
        host.tick(1000)
        assert(host.caption(logs) == "Access logs" and not host.exists(close))
    end
    click(back)
    host.tick(1000)
    assert(host.caption(admin) == "Administration" and not host.exists(back))
end

local function redirect_quotes(guest)
    if guest then
        rejected(quotes, logs, true)
        local diagnostic = host.diagnostic()
        assert(host.contains(diagnostic, "Unsupported remote menu child"), diagnostic)
        assert(not host.exists("stock_market_row 0"))
        return
    end
    click(quotes)
    assert(host.caption("menuscreen_subtitle") == "Market administration", host.diagnostic())
    assert(host.exists(logs) and not host.exists(quotes) and not host.exists("stock_market_row 0"))
    host.tick(1100)
    click(back)
    assert(host.exists(quotes) and not host.exists(logs) and not host.modal())
end

local function reload(manifest)
    host.manifest(manifest)
    host.key("F5", false)
end

local function replace()
    reload("routing")
    host.key("Space", false)
    local original = host.control(logs)
    host.key("Space", false)
    assert(host.control(logs) == original, "Main menu shortcut leaked into Administration")
    reload("routing")
    local accepted = host.control(logs)
    assert(accepted ~= original)
    reload("invalid")
    assert(host.modal() and host.contains(host.diagnostic(), "Rejected layout"))
    assert(host.control(logs) == accepted and not host.exists("partial"))
    host.dismiss()
    host.key("Space", false)
    assert(host.exists(close))
    host.key("Escape", false)
    assert(host.exists(logs))
    host.key("Escape", false)
    assert(host.exists(admin))
    host.key("Space", false)
    assert(host.exists(logs) and host.diagnostic() == "")
    host.key("Escape", false)
    reload("replacement")
    rejected("audit", close, true)
    assert(host.contains(host.diagnostic(), "Unavailable menu operation"))
end

local function stale(submenu)
    if submenu then
        click(admin)
        host.tick(1000)
    end
    local epoch = host.fact("access")
    assert(host.authenticate("operator", secret) and host.fact("access") > epoch)
    local before = host.record()
    host.activate(submenu and logs or admin)
    host.tick(1)
    assert(not host.exists(submenu and close or logs) and not host.modal() and host.record() == before)
end

local function rejected_return()
    assert(not host.permitted("host.admin"))
    click(quotes)
    local back = "stock_market_back"
    local button = host.control(back)
    click(back)
    assert(host.modal() and host.control(back) == button and not host.exists(logs))
    assert(host.contains(host.diagnostic(), "Unavailable remote return destination in eligibility policy"))
end

local function run(name)
    local guest = name == "guest" or name == "restricted-guest" or name == "redirect-guest" or name == "return-denied"
        or name == "forge-administration"
    if not login(name, guest) then return nil end
    if name == "guest" or name == "operator" then host.capture(name .. "-entry-market") end
    if name == "main-stale" or name == "admin-stale" then
        stale(name == "admin-stale")
        return nil
    end

    local before, epoch, disk = host.record(), host.fact("access"), host.disk()
    if name == "redirect-operator" or name == "redirect-guest" then
        redirect_quotes(guest)
    elseif name == "hide-quotes" or name == "forge-administration" then
        rejected(quotes, logs, true)
        assert(not host.exists("stock_market_row 0"))
        local diagnostic = host.diagnostic()
        if guest then
            assert(host.contains(diagnostic, "Unavailable or repeated remote child destination"), diagnostic)
        else
            assert(diagnostic == "", diagnostic)
        end
    elseif name == "return-denied" then
        rejected_return()
    elseif guest then
        browse(name == "restricted-guest")
    elseif name == "bad-admin" then
        rejected(admin, logs, true)
    elseif name == "reload" then
        replace()
    else
        administration(name)
    end
    assert(host.record() == before and host.fact("access") == epoch and host.disk() == disk)
    if name == "operator" or name == "restricted-operator" then
        click("worldmap_connect")
        assert(host.principal() == "" and not host.exists(admin) and not host.exists(close))
    end
    return nil
end

return {cases = cases, run = run}
