-- SPDX-License-Identifier: GPL-3.0-or-later
local navigation = { Return = "return", ["Keypad Enter"] = "return", Escape = "escape" }

local function report(view, source)
    return {
        view = view,
        snapshot = source,
        keys = navigation,
        observations = { form = "main-menu" },
    }
end

local function list(view, collection, observation)
    return {
        view = view,
        collection = collection,
        keys = navigation,
        observations = { list = observation },
    }
end

local function security(parent)
    return {
        view = "hacker-elite:remote-security",
        collection = "devices",
        parent = parent,
        keys = navigation,
        observations = { form = "main-menu" },
    }
end

local menu = {
    view = "hacker-elite:remote-menu",
    collection = "operations",
    keys = navigation,
    observations = { form = "main-menu" },
}

local routes = {
    ["internal.menu"] = menu,
    ["internal.admin"] = menu,
    ["test.menu"] = menu,
    ["academic.menu"] = menu,
    ["criminal.menu"] = menu,
    ["mainframe.menu"] = menu,
    ["lan-main-server.menu"] = menu,
    ["social-security.menu"] = menu,
    ["company.menu"] = menu,
    ["company.admin"] = menu,
    ["stock-market.menu"] = menu,
    ["stock-market.admin"] = menu,
    ["internal.security"] = security("administration"),
    ["company.security"] = security("administration"),
    ["criminal.security"] = security("main"),
    ["campaign.versions.read"] = report("hacker-elite:campaign-versions", "campaign.versions"),
    ["rankings.read"] = report("hacker-elite:agent-rankings", "rankings"),
    ["gateway.exchange"] = {
        view = "hacker-elite:gateway-catalogue",
        collection = "gateways",
        keys = navigation,
        observations = { list = "gateway-catalogue", form = "gateway-catalogue" },
    },
    ["help.read"] = {
        view = "hacker-elite:help",
        keys = navigation,
        observations = { root = "help-root", menu = "help-menu", document = "help-document" },
    },
    ["missions.contact"] = {
        view = "hacker-elite:mission-contact",
        collection = "replies",
        keys = {},
        observations = { form = "none" },
    },
    ["missions.list"] = list("hacker-elite:mission-board", "missions", "mission-board"),
    ["news.read"] = list("hacker-elite:news", "news", "none"),
    ["hardware.purchase"] = {
        view = "hacker-elite:hardware-market",
        collection = "hardware",
        keys = { Escape = "escape" },
        ignore_repeat = true,
        observations = { selector = "none", list = "none" },
    },
    ["software.purchase"] = list("hacker-elite:software-market", "software", "software-sales"),
}

local function open(operation)
    local route = routes[operation]
    if not route then return "" end
    if route.collection then host.collection(route.collection) end
    if route.snapshot then host.snapshot(route.snapshot) end
    if route.parent then host.parent(route.parent) end
    return route.view
end

local function handle(operation, kind, key, x, y, repeated)
    local route = assert(routes[operation])
    if kind == "action" then return key end
    if repeated and route.ignore_repeat then return "" end
    if kind == "key" then return route.keys[key] or "" end
    return ""
end

local function compose(operation, role)
    local route = assert(routes[operation])
    local tag = assert(route.observations[role], "Unknown view role " .. role)
    return tag
end

return { open = open, handle = handle, compose = compose }
