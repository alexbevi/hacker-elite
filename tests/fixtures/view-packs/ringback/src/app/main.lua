-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "desktop.dial" then return "hacker-elite:desktop-dialler" end
    if operation == "hud.header" then return "hacker-elite:hud-header" end
    if operation == "desktop.panes" then return "hacker-elite:desktop-panes" end
    if operation == "hud.toolbar" then return "hacker-elite:hud-toolbar" end
    if operation == "hud.notifications" then return "hacker-elite:hud-notifications" end
    if operation == "hud.cpu" then return "hacker-elite:hud-cpu" end
    if operation == "gateway.restore" then return "hacker-elite:gateway-login" end
    if operation == "gateway.disconnected" then return "hacker-elite:disconnected" end
    if operation == "gateway.links" then
        host.collection("links")
        return "hacker-elite:links"
    end
    if operation == "fixture.status" then return "ringback:status" end
    if operation == "phone.call" then
        host.snapshot("voice-phone")
        return "ringback:ringback"
    end
    return ""
end

local function handle(operation, kind, key)
    if operation == "connect" and kind == "site" then
        if key == "phone" then return "call" end
        if key == "company-public" then return "fixture.status" end
        if key == "gateway" then return "gateway.links" end
    end
    return kind == "action" and key or ""
end

return {open = open, handle = handle, compose = function() return "none" end}
