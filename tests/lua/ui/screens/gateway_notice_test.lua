-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("failure", "hacker-elite:connection-failure", "")
    host.test("disconnected", "hacker-elite:disconnected", "")
    host.test("upgrade", "hacker-elite:gateway-upgrade", "")
    return nil
end

local function check(connected, destination)
    local page = host.open()
    for _, running in ipairs({true, false}) do
        assert(host.flags(page, "ok", running, connected) == page)
        assert(host.command() == "open" and host.argument() == destination)
        assert(host.flags(page, "return", running, connected) == page)
        if running then
            assert(host.command() == "open" and host.argument() == destination)
        else
            assert(host.command() == "")
        end
        assert(host.flags(page, "escape", running, connected) == page and host.command() == "")
    end
end

local function dismiss()
    check(false, "gateway.links")
    return nil
end

local function upgrade()
    check(false, "gateway.links")
    check(true, "public-server.menu")
    return nil
end

return { cases = cases, disconnected = dismiss, failure = dismiss, upgrade = upgrade }
