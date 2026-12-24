-- SPDX-License-Identifier: GPL-3.0-or-later
local screens = {
    login = "login",
    ["loading.controls"] = "loading-controls",
    ["onboarding.connect"] = "initial-loading",
    ["public-server.about"] = "public-server-about",
    ["public-server.menu"] = "public-server-menu",
    ["public-server.membership"] = "public-server-membership",
    ["public-server.registration"] = "agent-registration",
    ["gateway.select"] = "gateway-selection",
    ["gateway.selected"] = "gateway-explanation",
    ["gateway.connect"] = "gateway-connection",
    ["gateway.startup"] = "gateway-boot",
}

local function open(operation)
    return "hacker-elite:" .. assert(screens[operation])
end

local function handle(operation, kind, key, x, y, repeated)
    if kind == "action" then return key end
    if kind ~= "sequence" then return "" end
    assert(x == 0 and y == 0 and not repeated)
    if operation == "onboarding.connect" then
        if key == "complete" then return "public-server.about" end
        return "public-server.registration"
    end
    assert(key == "return")
    return "public-server.membership"
end

return { open = open, handle = handle, compose = function() return "none" end }
