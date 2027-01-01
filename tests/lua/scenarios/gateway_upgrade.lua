-- SPDX-License-Identifier: GPL-3.0-or-later
local gateway, public = "127.0.0.1", "234.773.0.666"
local ok = "messagescreen_click 0 " .. gateway
local body = "messagescreen_message"

local function cases()
    for _, name in ipairs({"exchange", "recovery", "refused"}) do
        host.scenario(name, "en", "", "", "", 12345, false)
    end
    host.scenario("preview", "en", "", "", "upgrade", 12345, false)
    host.scenario("broken", "en", "broken-upgrade", "", "", 12345, false)
    host.scenario("recovery-login", "en", "entry-reason", "", "", 12345, false)
    host.scenario("exchange-reconnect", "en", "entry-reason", "", "", 12345, false)
    return nil
end

local function click(id)
    host.mouse(id, true)
    host.mouse(id, false)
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

local function preview()
    host.set("speed", 0)
    local world, old = host.record(), host.control(ok)
    host.tick(1)
    local partial = host.caption(body)
    assert(partial ~= "")
    reload("invalid")
    assert(host.control(ok) == old and host.caption(body) == partial)
    reload("replacement")
    assert(host.exists("hold") and not host.exists(ok))
    host.activate_retired(old)
    host.tick(1)
    click("hold")
    assert(host.exists("hold"), host.diagnostic())
    assert(host.record() == world, "world changed during reload")
    reload("original")
    local resumed = host.caption(body)
    assert(host.control(ok) ~= old and host.contains(resumed, partial))
    host.tick(250)
    assert(host.caption(body) ~= resumed and host.contains(host.caption(body), resumed))
    assert(host.record() == world)
    host.set("speed", 1)
    host.key("Keypad Enter", false)
end

local function check_failed_restore(disk, expected_error)
    local login = "okbutton 0 0 " .. gateway
    local old, world = host.control(login), host.record()
    local error = host.reopen_error()
    assert(host.contains(error, expected_error), error)
    assert(host.control(login) == old and not host.exists("partial"))
    assert(host.disk() == disk and host.record() == world)
    click(login)
    assert(host.exists("linksscreen_link 0"))
end

local function check_route(connected)
    assert(host.fact("connected") == (connected and 1 or 0))
    assert(host.hop(0) == gateway and host.hop(1) == (connected and public or "") and host.hop(2) == "")
end

local function run(name)
    host.set("speed", 1)
    host.set("selfDestructed", 1)
    if name == "exchange" or name == "exchange-reconnect" then
        host.ready_exchange("Gateway ALPHA       ", 1, 24, 0, 15000)
    elseif name == "refused" then
        host.private_site("128.185.0.8", public, false)
    end
    host.save()
    local disk = host.disk()
    if name == "broken" then
        check_failed_restore(disk, "Rejected layout")
        return nil
    elseif name == "exchange-reconnect" then
        check_failed_restore(disk, "Invalid desktop recovery connection request")
        return nil
    end

    host.reopen()
    if name == "recovery-login" then
        assert(host.exists("okbutton 0 0 " .. gateway) and not host.exists(ok))
        check_route(false)
        assert(host.disk() == disk)
        return nil
    end
    local connected = name == "recovery" or name == "preview"
    check_route(connected)
    local epoch = host.fact("access")
    assert(host.caption("messagescreen_maintitle") == "Gateway")
    assert(host.caption("messagescreen_subtitle") == "Upgrade complete")
    assert(host.caption(body) == "" and host.tooltip(ok) == "Click to continue")
    if name == "preview" then
        preview()
    else
        host.tick(1000)
        assert(host.contains(host.caption(body), "Your new gateway is now in service."))
        host.capture(name)
        host.set("speed", 0)
        host.key("Return", false)
        assert(host.exists(ok))
        click(ok)
    end
    assert(host.exists(connected and "publicserver_option0" or "linksscreen_link 0"))
    assert(not host.exists(ok) and host.diagnostic() == "")
    check_route(connected)
    assert(host.fact("access") == epoch and host.disk() == disk)
    return nil
end

return { cases = cases, run = run }
