-- SPDX-License-Identifier: GPL-3.0-or-later
local menus = (...).remote_menus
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

local welcome = {
    view = "hacker-elite:remote-welcome",
    keys = navigation,
    observations = { form = "welcome" },
}

local function login(view, observation)
    return {
        view = view,
        collection = "codes",
        keys = {},
        observations = { form = observation },
    }
end

local userid = login("hacker-elite:remote-userid", "user-id")
local password = login("hacker-elite:remote-password", "other")

local menu = {
    view = "hacker-elite:remote-menu",
    collection = "operations",
    keys = navigation,
    observations = { form = "main-menu" },
}

local routes = {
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

for _, site in ipairs({
    "internic", "introversion", "protovision", "plot-personal", "bank",
    "lan-main-server", "lan-authentication", "lan-modem", "lan-terminal", "lan-log-server",
}) do
    routes[site .. ".password"] = password
end

local landings = {}

local function register_site(site, first)
    landings[site] = first
    routes[site .. ".userid"] = userid
    if first == "welcome" then routes[site .. ".welcome"] = welcome end
end

register_site("internal", "userid")
register_site("company", "userid")
register_site("files", "userid")
register_site("test", "welcome")
register_site("academic", "welcome")
register_site("social-security", "welcome")
register_site("criminal", "welcome")
register_site("bank")
register_site("stock-market")
register_site("mainframe")

local function route_for(operation)
    if menus[operation] then return menu end
    return routes[operation]
end

local function open(operation)
    local route = route_for(operation)
    if not route then return "" end
    if route.collection then host.collection(route.collection) end
    if route.snapshot then host.snapshot(route.snapshot) end
    if route.parent then host.parent(route.parent) end
    return route.view
end

local function handle(operation, kind, key, x, y, repeated)
    if operation == "connect" and kind == "site" then return landings[key] or "" end
    local route = assert(route_for(operation))
    if kind == "action" then return key end
    if repeated and route.ignore_repeat then return "" end
    if kind == "key" then return route.keys[key] or "" end
    return ""
end

local function compose(operation, role)
    local route = assert(route_for(operation))
    local tag = assert(route.observations[role], "Unknown view role " .. role)
    return tag
end

return { open = open, handle = handle, compose = compose }
