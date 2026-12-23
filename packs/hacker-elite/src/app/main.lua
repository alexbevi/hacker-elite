-- SPDX-License-Identifier: GPL-3.0-or-later
local routes = {
    ["help.read"] = {
        view = "hacker-elite:help",
        keys = { Return = "return", ["Keypad Enter"] = "return", Escape = "escape" },
        observations = { root = "help-root", menu = "help-menu", document = "help-document" },
    },
}

local function open(operation)
    local route = routes[operation]
    return route and route.view or ""
end

local function handle(operation, kind, key)
    local route = assert(routes[operation])
    if kind == "action" then return key end
    if kind == "key" then return route.keys[key] or "" end
    return ""
end

local function compose(operation, role)
    local route = assert(routes[operation])
    local tag = assert(route.observations[role], "Unknown view role " .. role)
    return tag
end

return { open = open, handle = handle, compose = compose }
