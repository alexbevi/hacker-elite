-- SPDX-License-Identifier: GPL-3.0-or-later
local routes = {
    login = "hacker-elite:login",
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
    ["orientation"] = "prompt:orientation",
    ["gateway.links"] = "hacker-elite:links",
}

local function open(operation)
    if operation == "gateway.links" then host.collection("links") end
    return assert(routes[operation])
end

local function handle(operation, kind, key)
    return kind == "action" and key or ""
end

return { open = open, handle = handle, compose = function() return "none" end }
