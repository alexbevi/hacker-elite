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

local userid = {
    view = "hacker-elite:remote-userid",
    collection = "codes",
    keys = {},
    observations = { form = "user-id" },
}

local menu = {
    view = "hacker-elite:remote-menu",
    collection = "operations",
    keys = navigation,
    observations = { form = "main-menu" },
}

local routes = {
    ["test.welcome"] = welcome,
    ["academic.welcome"] = welcome,
    ["social-security.welcome"] = welcome,
    ["criminal.welcome"] = welcome,
    ["internal.userid"] = userid,
    ["test.userid"] = userid,
    ["company.userid"] = userid,
    ["files.userid"] = userid,
    ["academic.userid"] = userid,
    ["social-security.userid"] = userid,
    ["criminal.userid"] = userid,
    ["mainframe.userid"] = userid,
    ["bank.userid"] = userid,
    ["stock-market.userid"] = userid,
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
