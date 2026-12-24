-- SPDX-License-Identifier: GPL-3.0-or-later
local routes = {
    login = "hacker-elite:login",
    ["desktop.dial"] = "hacker-elite:desktop-dialler",
    ["onboarding.connect"] = "hacker-elite:initial-loading",
    ["hud.header"] = "hacker-elite:hud-header",
    ["desktop.panes"] = "hacker-elite:desktop-panes",
    ["hud.toolbar"] = "hacker-elite:hud-toolbar",
    ["map.compact"] = "hacker-elite:compact-map",
    ["map.expanded"] = "hacker-elite:expanded-map",
    ["hud.notifications"] = "hacker-elite:hud-notifications",
    ["hud.cpu"] = "hacker-elite:hud-cpu",
    ["gateway.restore"] = "hacker-elite:gateway-login",
    ["loading.controls"] = "hacker-elite:loading-controls",
    ["gateway.startup"] = "hacker-elite:gateway-boot",
    ["gateway.boot"] = "hacker-elite:gateway-started",
    ["gateway.setup"] = "hacker-elite:gateway-setup",
    ["gateway.links"] = "hacker-elite:links",
    ["public-server.about"] = "hacker-elite:public-server-about",
    ["public-server.menu"] = "hacker-elite:public-server-menu",
    ["public-server.membership"] = "hacker-elite:public-server-membership",
    ["public-server.registration"] = "hacker-elite:agent-registration",
    ["public-server.benefits"] = "membership:benefits",
}

local function open(operation)
    if operation == "gateway.links" then host.collection("links") end
    return routes[operation] or ""
end

local function handle(operation, kind, key)
    if operation == "connect" and kind == "site" and key == "public-server" then return "about" end
    if kind == "sequence" then
        if operation == "onboarding.connect" and key == "complete" then return "public-server.membership" end
        if key == "return" then return "public-server.about" end
    end
    if kind == "action" then return key end
    if kind == "key" and (key == "Return" or key == "Keypad Enter") then return "return" end
    return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
