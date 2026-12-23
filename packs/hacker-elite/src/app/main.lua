-- SPDX-License-Identifier: GPL-3.0-or-later
local navigation = { Return = "return", ["Keypad Enter"] = "return", Escape = "escape" }
local routes = {
    ["campaign.versions.read"] = {
        view = "hacker-elite:campaign-versions",
        snapshot = "campaign.versions",
        keys = navigation,
        observations = { form = "main-menu" },
    },
    ["help.read"] = {
        view = "hacker-elite:help",
        keys = navigation,
        observations = { root = "help-root", menu = "help-menu", document = "help-document" },
    },
    ["news.read"] = {
        view = "hacker-elite:news",
        collection = "news",
        keys = navigation,
        observations = { list = "none" },
    },
}

local function open(operation)
    local route = routes[operation]
    if not route then return "" end
    if route.collection then host.collection(route.collection) end
    if route.snapshot then host.snapshot(route.snapshot) end
    return route.view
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
