-- SPDX-License-Identifier: GPL-3.0-or-later
local server = "234.773.0.666"
local message, ok = "publicserver_message", "publicserver_ok"

local function cases()
    host.scenario("menu", "en", "", "", "server-menu", 12345, false)
    host.scenario("about", "en", "", "", "about", 12345, false)
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
end

local function connect()
    host.set("speed", 1)
    host.save()
    host.reopen()
    click("okbutton 0 0 127.0.0.1")
    host.advance(1000)
    click("linksscreen_link " .. host.link(server))
    for _ = 1, 15 do
        if not host.exists("dialler.number") then break end
        host.tick(110)
    end
    assert(host.exists(ok) and not host.exists("onboarding_return"), host.diagnostic())
end

local function bounds(id, x, y, width, height)
    local left, top = host.bounds(id, "x"), host.bounds(id, "y")
    assert(left == x and top == y, id .. " expected " .. x .. "," .. y .. " got " .. left .. "," .. top)
    assert(host.bounds(id, "w") == width and host.bounds(id, "h") == height, id)
end

local function layout()
    bounds("publicserver_maintitle", 80, 60, 350, 25)
    bounds("publicserver_subtitle", 80, 80, 350, 20)
    bounds(message, 50, 120, 400, 245)
    bounds(ok, 300, 370, 40, 20)
    assert(host.caption("publicserver_maintitle") == "Uplink")
    assert(host.caption("publicserver_subtitle") == "About us")
    assert(host.caption(ok) == "OK" and host.tooltip(ok) == "OK")
    assert(host.caption(message) == "")
end

local function reload(name)
    host.manifest(name)
    host.key("F5", false)
    local error = host.diagnostic()
    if name == "invalid" then
        assert(host.contains(error, "Rejected layout") and host.modal(), error)
        assert(not host.exists("partial"))
        host.dismiss()
    else
        assert(error == "", error)
    end
end

local function menu()
    local icon, option = "publicserver_icon0", "publicserver_option1"
    host.set("speed", 0)
    local epoch, world, disk = host.fact("access"), host.record(), host.disk()
    local previous = host.control(ok)
    host.graphic("menuscreenoption_c.tif", false)
    click(ok)
    assert(host.modal() and host.diagnostic() ~= "")
    assert(host.control(ok) == previous and not host.exists(icon))
    host.dismiss()
    host.graphic("menuscreenoption_c.tif", true)
    click(ok)
    assert(not host.exists("onboarding_return"))
    bounds("publicserver_maintitle", 80, 60, 350, 25)
    bounds("publicserver_subtitle", 80, 80, 350, 20)
    assert(host.caption("publicserver_maintitle") == "Uplink")
    assert(host.caption("publicserver_subtitle") == "Public server Main Menu")
    bounds(icon, -350, 120, 16, 16)
    bounds(option, -300, 145, 300, 32)
    assert(host.tooltip(icon) == "Find out who we are and what we do")
    assert(host.caption(option) == "Register as an Agent")
    assert(host.tooltip(option) == "Click to register yourself as a new Uplink Agent")

    host.tick(250)
    bounds(icon, -126, 124, 16, 16)
    bounds(option, -191, 147, 300, 32)
    local old = host.control(icon)
    reload("invalid")
    assert(host.control(icon) == old)
    reload("replacement")
    host.activate_retired(old)
    assert(host.exists("preview_about") and not host.exists(message))
    reload("original")
    assert(host.control(icon) ~= old)
    -- Each F5 advances the input clock by one millisecond.
    bounds(icon, -123, 125, 16, 16)
    host.tick(247)
    bounds(icon, 100, 130, 16, 16)
    bounds(option, -81, 149, 300, 32)
    host.tick(500)
    bounds(option, 140, 155, 300, 32)
    click(icon)
    assert(host.exists(message))
    host.graphic("menuscreenoption.tif", false)
    click(ok)
    host.tick(1000)
    click(option)
    assert(host.exists("publicserver_cancel"))
    click("publicserver_cancel")
    host.tick(1000)
    click("publicserver_icon1")
    click("publicserver_cancel")
    host.tick(500)
    click("publicserver_option0")
    host.graphic("menuscreenoption.tif", true)
    assert(host.exists(message) and host.diagnostic() == "")
    assert(host.fact("access") == epoch and host.hop(1) == server)
    assert(host.record() == world and host.disk() == disk)
    return nil
end

local function run(name)
    connect()
    if name == "menu" then return menu() end
    layout()
    host.set("speed", 0)
    local epoch, world, disk = host.fact("access"), host.record(), host.disk()
    host.tick(1000)
    local partial, old = host.caption(message), host.control(ok)
    assert(host.contains(partial, "Welcome to the Uplink Public Access Server."))
    host.key("Return", false)
    reload("invalid")
    assert(host.control(ok) == old and host.caption(message) == partial)
    host.mouse(ok, true)
    reload("replacement")
    host.mouse("desktop_preview", false)
    host.activate_retired(old)
    host.tick(1)
    assert(host.exists("desktop_preview") and not host.exists(ok) and not host.modal())
    click("desktop_preview")
    assert(host.modal() and host.contains(host.diagnostic(), "Invalid public server destination"))
    host.dismiss()
    reload("original")
    assert(host.contains(host.caption(message), partial) and host.control(ok) ~= old)
    host.tick(250)
    assert(host.caption(message) ~= partial and host.contains(host.caption(message), partial))
    click(ok)
    assert(host.exists("publicserver_option0") and not host.exists(message))
    assert(host.fact("access") == epoch and host.hop(1) == server)
    assert(host.record() == world and host.disk() == disk)
    return nil
end

return { cases = cases, run = run }
