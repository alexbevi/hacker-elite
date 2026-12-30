-- SPDX-License-Identifier: GPL-3.0-or-later
local menus = (...).remote_menus.options
local landings = (...).remote_landings.defaults
local topics = (...).service_topics
local startup = (...).startup
local escape_only = { Escape = "escape" }
local navigation = { Return = "return", ["Keypad Enter"] = "return", Escape = "escape" }

local function report(view, source)
    return {
        view = view,
        snapshot = source,
        keys = navigation,
        observations = { form = "main-menu" },
    }
end

local function list(view, collection, observation, keys)
    return {
        view = view,
        collection = collection,
        keys = keys or navigation,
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

local function form(view, observation, collection, keys)
    return {
        view = view,
        collection = collection,
        keys = keys or {},
        observations = { form = observation },
    }
end

local function adapted(route, adapter)
    local result = {}
    for key, value in pairs(route) do result[key] = value end
    result.adapter = adapter
    return result
end

local function sequence(view, complete)
    local route = form(view, "none")
    route.exits = { ["return"] = "login", complete = complete }
    return route
end

local welcome = form("hacker-elite:remote-welcome", "welcome", nil, navigation)
local userid = adapted(form("hacker-elite:remote-userid", "user-id", "codes"), "userid")
local password = adapted(form("hacker-elite:remote-password", "other", "codes"), "password")
local challenges = form("hacker-elite:remote-challenges", "none", "challenges")
local cypher = adapted(form("hacker-elite:remote-cypher", "none"), "cypher")
local voice = adapted(form("hacker-elite:remote-voice", "none"), "voice")
local phone = form("hacker-elite:remote-phone", "none")
phone.snapshot = "voice-phone"
local acknowledge = { Return = "return", ["Keypad Enter"] = "return" }
local public_welcome = form("hacker-elite:public-welcome", "none", nil, acknowledge)
local registration = form("hacker-elite:account-registration", "other", nil, acknowledge)
local public_menu = form("hacker-elite:public-menu", "none")
local menu = form("hacker-elite:remote-menu", "main-menu", "operations", navigation)

local logs = list("hacker-elite:remote-logs", "logs", "other", escape_only)

local links = form("hacker-elite:links", "none", "links")
local ending = form("hacker-elite:ending", "none")
local bank_payment = form("hacker-elite:bank-transfer", "other", nil, navigation)

local routes = {
    ["login"] = form("hacker-elite:login", "none"),
    ["hud.header"] = form("hacker-elite:hud-header", "none"),
    ["hud.toolbar"] = form("hacker-elite:hud-toolbar", "none"),
    ["hud.notifications"] = form("hacker-elite:hud-notifications", "none"),
    ["desktop.panes"] = form("hacker-elite:desktop-panes", "none"),
    ["pane.mail"] = form("hacker-elite:mail-reader", "none"),
    ["pane.mission"] = form("hacker-elite:mission-details", "none"),
    ["hud.cpu"] = form("hacker-elite:hud-cpu", "none"),
    ["quicksaves"] = form("hacker-elite:quicksaves", "none", "slots"),
    ["ending"] = ending,
    ["gateway.loss"] = ending,
    ["report"] = form("hacker-elite:obituary", "none"),
    ["credits"] = form("hacker-elite:makers", "none"),
    ["login.options"] = {
        view = "hacker-elite:options",
        keys = navigation,
        ignore_repeat = true,
        observations = { form = "none" },
    },
    ["profile.loading"] = form("hacker-elite:profile-loading", "none"),
    ["profile.feedback"] = form("hacker-elite:profile-feedback", "none"),
    ["desktop.dial"] = form("hacker-elite:desktop-dialler", "none"),
    ["loading.controls"] = form("hacker-elite:loading-controls", "none"),
    ["onboarding.connect"] = sequence("hacker-elite:initial-loading", "public-server.about"),
    ["gateway.startup"] = sequence("hacker-elite:gateway-boot"),
    ["gateway.connect"] = sequence("hacker-elite:gateway-connection"),
    ["public-server.about"] = form("hacker-elite:public-server-about", "none", nil, acknowledge),
    ["public-server.membership"] = form("hacker-elite:public-server-membership", "none", nil, acknowledge),
    ["public-server.registration"] = form("hacker-elite:agent-registration", "none"),
    ["public-server.menu"] = form("hacker-elite:public-server-menu", "none"),
    ["gateway.select"] = form("hacker-elite:gateway-selection", "none"),
    ["gateway.selected"] = form("hacker-elite:gateway-explanation", "none", nil, acknowledge),
    ["gateway.links"] = links,
    ["gateway.boot"] = form("hacker-elite:gateway-started", "none"),
    ["gateway.setup"] = form("hacker-elite:gateway-setup", "none"),
    ["gateway.restore"] = form("hacker-elite:gateway-login", "none"),
    ["gateway.upgrade"] = form("hacker-elite:gateway-upgrade", "none", nil, acknowledge),
    ["gateway.connection-failure"] = form("hacker-elite:connection-failure", "none", nil, acknowledge),
    ["gateway.disconnected"] = form("hacker-elite:disconnected", "none", nil, acknowledge),
    ["internic.directory"] = links,
    ["links.list"] = links,
    ["records.read"] = {
        view = "hacker-elite:host-records",
        snapshot = "record",
        keys = {},
        observations = { form = "other" },
    },
    ["console.open"] = form("hacker-elite:remote-console", "none"),
    ["files.list"] = adapted(list("hacker-elite:remote-files", "files", "file-server", escape_only), "files.list"),
    ["logs.read"] = adapted(logs, "logs.read"),
    ["bank.statement.read"] = adapted(logs, "bank.statement.read"),
    ["lan.preview"] = form("hacker-elite:lan-preview", "none"),
    ["lan.radio"] = form("hacker-elite:lan-radio", "none", nil, acknowledge),
    ["lan.status"] = form("hacker-elite:lan-status", "none", nil, acknowledge),
    ["service.notice"] = form("hacker-elite:service-notice", "none", nil, acknowledge),
    ["andromeda.public-welcome"] = public_welcome,
    ["introversion.public-welcome"] = public_welcome,
    ["company.public-welcome"] = public_welcome,
    ["internic.public-welcome"] = public_welcome,
    ["stock-market.public-welcome"] = public_welcome,
    ["internic.public-menu"] = public_menu,
    ["stock-market.public-menu"] = public_menu,
    ["bank.public-menu"] = adapted(public_menu, "bank.public-menu"),
    ["bank.registration"] = registration,
    ["bank.registration-confirmation"] = registration,
    ["stock-market.registration"] = registration,
    ["stock-market.registration-confirmation"] = registration,
    ["stock-market.quotes"] = form("hacker-elite:stock-market", "other"),
    ["bank.customer-menu"] = form("hacker-elite:bank-menu", "other"),
    ["bank.payment"] = adapted(bank_payment, "bank.payment"),
    ["bank.loan-borrowing"] = bank_payment,
    ["bank.loan-repayment"] = bank_payment,
    ["bank.account-overview"] = adapted(form("hacker-elite:bank-account", "other", nil, escape_only),
                                         "bank.account-overview"),
    ["internic.public-admin"] = public_menu,
    ["bank.public-admin"] = public_menu,
    ["company.contacts"] = form("hacker-elite:company-contacts", "none"),
    ["bank.contacts"] = form("hacker-elite:company-contacts", "none", nil, escape_only),
    ["phone.call"] = phone,
    ["internal.cypher"] = cypher,
    ["internal.security"] = security("administration"),
    ["company.security"] = security("administration"),
    ["criminal.security"] = security("main"),
    ["criminal.records"] = form("hacker-elite:criminal-records", "other", "criminal-records", escape_only),
    ["academic.records"] = form("hacker-elite:academic-records", "other", "academic-records", escape_only),
    ["social-security.records"] = form("hacker-elite:social-security-records", "other", "social-security-records", escape_only),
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
    ["missions.contact"] = form("hacker-elite:mission-contact", "none", "replies"),
    ["missions.list"] = list("hacker-elite:mission-board", "missions", "mission-board"),
    ["plot-personal.topic.mail"] = form("hacker-elite:personal-mail", "none", nil, acknowledge),
    [topics.operation("protovision", "exercise")] = form("hacker-elite:signal-exercise", "none"),
    ["news.read"] = list("hacker-elite:news", "news", "none"),
    ["hardware.purchase"] = {
        view = "hacker-elite:hardware-market",
        collection = "hardware",
        keys = escape_only,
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

for _, site in ipairs({"criminal", "bank", "mainframe", "lan-main-server", "lan-authentication"}) do
    routes[site .. ".challenges"] = challenges
    routes[site .. ".cypher"] = cypher
end

for _, site in ipairs({"bank", "mainframe", "lan-main-server", "computer"}) do
    routes[site .. ".voice"] = voice
end

topics.register(routes, form("hacker-elite:topic-index", "none"),
    form("hacker-elite:service-topic", "none", nil, acknowledge))

for _, site in ipairs({
    "internal", "company", "files", "test", "academic", "social-security", "criminal", "bank", "stock-market", "mainframe",
}) do
    routes[site .. ".userid"] = userid
    local welcome_route = site .. ".welcome"
    if landings[site] == welcome_route then routes[welcome_route] = welcome end
end

local function route_for(operation)
    if menus[operation] then return menu end
    return routes[operation]
end

local function open(operation)
    if operation == "desktop.task-window" then return "hacker-elite:task-window-routing" end
    local route = route_for(operation)
    if not route then return "" end
    if route.collection then host.collection(route.collection) end
    if route.snapshot then host.snapshot(route.snapshot) end
    if route.parent then host.parent(route.parent) end
    if route.adapter then host.adapter(route.adapter) end
    return route.view
end

local function handle(operation, kind, key, x, y, repeated)
    if operation == "startup" then return startup.handle(kind, key) end
    if operation == "connect" and kind == "site" then return landings[key] or "" end
    local route = assert(route_for(operation))
    if kind == "sequence" then return route.exits and route.exits[key] or "" end
    if kind == "action" then return key end
    if kind == "restore" and operation == "hud.header" and key == "0" then return "dialog" end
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
