-- SPDX-License-Identifier: GPL-3.0-or-later
local title, body = "messagescreen_maintitle", "messagescreen_message"
local menu = "menuscreen_maintitle"

local function ok(address)
    return "messagescreen_click 1 " .. address
end

local function internic(name, address)
    host.connect(address, false)
    assert(host.caption(title) == "InterNIC" and host.bounds(ok(address), "w") == 40)
    host.frames(20)
    local text = "Welcome to the Internet Information Center.\n\nUse of this service is free and open to all."
    if name == "catalog" then text = "Centre é public" end
    assert(host.caption(body) == text)
    host.watch(ok(address))
    host.click("worldmap_smallmap")
    host.frames(12)
    host.key("Return", false)
    assert(host.released() and not host.exists("worldmap_close"))
    local browse = "menuscreentext 0 2 " .. address
    assert(host.exists(browse))
    host.frames(12)
    local before = host.record()
    host.click(browse)
    assert(host.exists("linksscreen_close") and host.record() == before and not host.authorized())
    host.click("linksscreen_close")
    host.frames(12)
end

local function bank(name, address)
    host.connect(address, true)
    host.frames(12)
    assert(host.caption(menu) == (name == "named-bank" and "Lua Uplink" or "Uplink"))
    assert(host.caption("menuscreentext 2 2 " .. address) == "Manage Existing Account")
    assert(not host.exists("bank_option0"))
    if name ~= "unknown" then host.proxy(false) end
    host.click("menuscreenimage 3 6 " .. address)
    assert(not host.authorized())
    if host.high_security(address) then
        assert(host.exists("highsecurity_proceed") and not host.modal())
    else
        assert(host.modal())
        host.dismiss()
    end
end

local function visit(name, directory, bank_address)
    internic(name, directory)
    if name ~= "unknown" then host.proxy(true) end
    host.home()
    bank(name, bank_address)
    host.home()
    return nil
end

local function failed_entry(name, directory, bank_address)
    if name == "private-bank" then
        host.click("linksscreen_link " .. host.link(bank_address))
        host.frames(30)
        assert(not host.connected() and not host.authorized() and not host.security())
        assert(not host.exists(menu) and host.caption(title) == "Failed to establish connection")
    elseif name == "bad-body" then
        local before = host.record()
        host.click("linksscreen_link " .. host.link(directory))
        for i = 1, 30 do
            if not host.exists("dialler.number") then break end
            host.tick(110)
        end
        assert(host.modal() and not host.connected() and host.exists("linksscreen_link 0"))
        assert(host.record() == before)
    else
        assert(name == "bad-image")
        host.connect(directory, false)
        host.frames(20)
        local before, button = host.record(), host.control(ok(directory))
        host.hide_image("menuscreenoption.tif", true)
        host.click(ok(directory))
        assert(host.modal() and host.control(ok(directory)) == button and not host.exists(menu))
        assert(host.record() == before and host.diagnostic() ~= "")
        host.hide_image("menuscreenoption.tif", false)
        host.dismiss()
        host.click(ok(directory))
        host.frames(1)
        assert(host.exists(menu))
    end
    return nil
end

local function market(name, address)
    host.connect(address, false)
    assert(host.caption(title) == "Stock Market")
    host.click(ok(address))
    host.frames(12)
    local information = "menuscreentext 2 0 " .. address
    local login = "menuscreentext 0 4 " .. address
    local registration = "menuscreentext 1 2 " .. address
    assert(host.caption(information) == "Information")
    assert(host.bounds(login, "y") < host.bounds(registration, "y"))
    assert(host.bounds(registration, "y") < host.bounds(information, "y"))
    host.snapshot()
    host.click(information)
    host.frames(20)
    assert(host.caption(title) == "Stock Market" and not host.exists(information))
    assert(host.contains(host.caption(body), "guest as both username and password"))
    assert(host.contains(host.caption(body), "Register an account to trade shares"))
    host.key("Keypad Enter", false)
    host.frames(12)
    assert(host.same_world_except_date() and not host.authorized())
    assert(host.caption(information) == "Information")
    host.click(login)
    return nil
end

return { visit = visit, failed_entry = failed_entry, market = market }
