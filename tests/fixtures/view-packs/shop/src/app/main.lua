-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "login" then return "hacker-elite:login" end
    if operation == "desktop.dial" then return "hacker-elite:desktop-dialler" end
    if operation == "hud.header" then return "hacker-elite:hud-header" end
    if operation == "desktop.panes" then return "hacker-elite:desktop-panes" end
    if operation == "hud.toolbar" then return "hacker-elite:hud-toolbar" end
    if operation == "map.compact" then return "hacker-elite:compact-map" end
    if operation == "map.expanded" then return "hacker-elite:expanded-map" end
    if operation == "hud.notifications" then return "hacker-elite:hud-notifications" end
    if operation == "hud.cpu" then return "hacker-elite:hud-cpu" end
    if operation == "gateway.restore" then return "hacker-elite:gateway-login" end
    if operation == "gateway.links" then
        host.collection("links")
        return "hacker-elite:links"
    end
    if operation ~= "software.purchase" then return "" end
    host.collection("software")
    return "hacker-elite:software-market"
end

local function handle(operation, kind, key)
    if operation == "connect" then return key == "company" and "userid" or "welcome" end
    if kind == "action" then return key end
    if key == "Space" then return "return" end
    if key == "Escape" then return "escape" end
    return ""
end

local function compose(operation, role)
    if operation == "desktop.panes" or operation == "map.compact" or operation == "map.expanded" then return "none" end
    if operation == "hud.header" or operation == "hud.toolbar" or operation == "hud.cpu" or operation == "hud.notifications" then return "none" end
    if operation == "gateway.restore" or operation == "gateway.links" then return "none" end
    assert(operation == "software.purchase" and role == "list")
    return "software-sales"
end

return { open = open, handle = handle, compose = compose }
