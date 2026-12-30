-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("loading", "hacker-elite:entry", "")
    host.test("gateway_dialogs", "hacker-elite:entry", "")
    host.test("gateway_notices", "hacker-elite:entry", "")
    host.test("links", "hacker-elite:entry", "")
    host.test("records", "hacker-elite:entry", "")
    host.test("console", "hacker-elite:entry", "")
    host.test("sparse_lists", "hacker-elite:entry", "")
    host.test("connect", "hacker-elite:entry", "")
    host.test("welcome", "hacker-elite:entry", "")
    host.test("challenges", "hacker-elite:entry", "")
    host.test("quotes", "hacker-elite:entry", "")
    host.test("registration", "hacker-elite:entry", "")
    host.test("payment", "hacker-elite:entry", "")
    host.test("account_overview", "hacker-elite:entry", "")
    host.test("customer_menu", "hacker-elite:entry", "")
    host.test("public_services", "hacker-elite:entry", "")
    host.test("contacts", "hacker-elite:entry", "")
    host.test("phone", "hacker-elite:entry", "")
    host.test("voice", "hacker-elite:entry", "")
    host.test("cypher", "hacker-elite:entry", "")
    host.test("password", "hacker-elite:entry", "")
    host.test("userid", "hacker-elite:entry", "")
    host.test("menu", "hacker-elite:entry", "")
    host.test("security", "hacker-elite:entry", "")
    host.test("remote", "hacker-elite:entry", "")
    host.test("missions", "hacker-elite:entry", "")
    host.test("gateways", "hacker-elite:entry", "")
    host.test("hardware", "hacker-elite:entry", "")
    host.test("market", "hacker-elite:entry", "")
    host.test("shop", "hacker-elite:entry", "shop")
    return nil
end

local function event(operation, kind, key, repeated)
    return host.event(operation, kind, key, 0, 0, repeated or false)
end

local function loading()
    assert(event("onboarding.connect", "sequence", "complete") == "public-server.about")
    for _, source in ipairs({"onboarding.connect", "gateway.connect", "gateway.startup"}) do
        assert(event(source, "sequence", "return") == "login")
        assert(event(source, "sequence", "retry") == "")
    end
    assert(event("gateway.connect", "sequence", "complete") == "")
    assert(event("gateway.startup", "sequence", "complete") == "")
    return nil
end

local function report(operation, target, snapshot, exit)
    assert(host.lookup(operation) == target)
    assert(host.collection() == "" and host.snapshot() == snapshot)
    assert(event(operation, "action", exit) == exit)
    assert(event(operation, "key", "Escape") == "escape")
    assert(event(operation, "key", "Return") == "return")
    assert(host.observe(operation, "form") == "main-menu")
end

local function check_dialog(operation, view, enter)
    assert(host.lookup(operation) == "hacker-elite:" .. view)
    assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
    assert(host.observe(operation, "form") == "none")
    assert(event(operation, "action", "ok") == "ok")
    assert(event(operation, "key", "Return") == enter)
    assert(event(operation, "key", "Keypad Enter") == enter)
    assert(event(operation, "key", "Escape") == "")
end

local function gateway_dialogs()
    check_dialog("gateway.boot", "gateway-started", "")
    check_dialog("gateway.setup", "gateway-setup", "")
    check_dialog("gateway.restore", "gateway-login", "")
    return nil
end

local function gateway_notices()
    check_dialog("gateway.disconnected", "disconnected", "return")
    check_dialog("gateway.connection-failure", "connection-failure", "return")
    check_dialog("gateway.upgrade", "gateway-upgrade", "return")
    return nil
end

local function links()
    for _, operation in ipairs({"gateway.links", "internic.directory", "links.list"}) do
        assert(host.lookup(operation) == "hacker-elite:links")
        assert(host.collection() == "links" and host.snapshot() == "" and host.parent() == "")
        assert(host.observe(operation, "form") == "none")
        assert(event(operation, "action", "row") == "row")
        assert(event(operation, "key", "Escape") == "")
    end
    return nil
end

local function records()
    local operation = "records.read"
    assert(host.lookup(operation) == "hacker-elite:host-records")
    assert(host.collection() == "" and host.snapshot() == "record" and host.parent() == "")
    assert(host.observe(operation, "form") == "other")
    assert(event(operation, "action", "next") == "next")
    assert(event(operation, "key", "Return") == "" and event(operation, "key", "Escape") == "")
    return nil
end

local function console()
    local operation = "console.open"
    assert(host.lookup(operation) == "hacker-elite:remote-console")
    assert(host.collection() == "" and host.snapshot() == "")
    assert(host.observe(operation, "form") == "none")
    assert(event(operation, "action", "edit") == "edit")
    assert(event(operation, "action", "submit") == "submit")
    assert(event(operation, "key", "Return") == "")
    assert(event(operation, "key", "Escape") == "")
    return nil
end

local function sparse_lists()
    local function check(operation, target, observation, collection)
        assert(host.lookup(operation) == target)
        assert(host.collection() == (collection or "") and host.snapshot() == "")
        assert(host.adapter() == operation)
        assert(host.observe(operation, "list") == observation)
        assert(event(operation, "key", "Escape") == "escape")
        assert(event(operation, "key", "Escape", true) == "escape")
        assert(event(operation, "key", "Return") == "")
        for _, action in ipairs({"pick", "scroll", "close"}) do
            assert(event(operation, "action", action) == action)
        end
    end
    check("files.list", "hacker-elite:remote-files", "file-server", "files")
    check("logs.read", "hacker-elite:remote-logs", "other", "logs")
    check("bank.statement.read", "hacker-elite:remote-logs", "other", "logs")
    return nil
end

local function connect()
    for _, site in ipairs({"internal", "company", "files"}) do
        assert(event("connect", "site", site) == site .. ".userid", site)
    end
    for _, site in ipairs({"test", "academic", "social-security", "criminal"}) do
        assert(event("connect", "site", site) == site .. ".welcome", site)
    end
    local public_services = {
        bank = {"bank.public-menu", "public-menu"},
        internic = {"internic.public-welcome", "public-welcome"},
        ["stock-market"] = {"stock-market.public-welcome", "public-welcome"},
        ["company-public"] = {"company.public-welcome", "public-welcome"},
        ["lan-router"] = {"lan.status", "lan-status"},
        ["access-terminal"] = {"service.notice", "service-notice"},
        ["fixed-notice"] = {"service.notice", "service-notice"},
    }
    for site, expected in pairs(public_services) do
        local operation = event("connect", "site", site)
        assert(operation == expected[1] and host.lookup(operation) == "hacker-elite:" .. expected[2], site)
    end
    for _, site in ipairs({"introversion", "andromeda"}) do
        assert(event("connect", "site", site) == "public-welcome", site)
    end
    for _, site in ipairs({"plot-personal", "protovision"}) do
        local operation = event("connect", "site", site)
        assert(operation == site .. ".password" and host.lookup(operation) == "hacker-elite:remote-password", site)
        assert(host.collection() == "codes", site)
    end
    local gateway_landing = event("connect", "site", "gateway")
    assert(gateway_landing == "gateway.links" and host.lookup(gateway_landing) == "hacker-elite:links")
    assert(host.collection() == "links")
    local public_landing = event("connect", "site", "public-server")
    assert(public_landing == "public-server.about")
    assert(host.lookup(public_landing) == "hacker-elite:public-server-about")
    local phone_landing = event("connect", "site", "phone")
    assert(phone_landing == "phone.call" and host.lookup(phone_landing) == "hacker-elite:remote-phone")
    assert(host.collection() == "")
    local challenge_landing = event("connect", "site", "mainframe")
    assert(challenge_landing == "mainframe.challenges")
    assert(host.lookup(challenge_landing) == "hacker-elite:remote-challenges")
    assert(host.collection() == "challenges")
    for _, site in ipairs({"lan-main-server", "unknown"}) do
        assert(event("connect", "site", site) == "", site)
    end
    return nil
end

local function welcome()
    for _, site in ipairs({"test", "academic", "social-security", "criminal"}) do
        local route = site .. ".welcome"
        assert(host.lookup(route) == "hacker-elite:remote-welcome")
        assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
        assert(event(route, "action", "start") == "start")
        assert(event(route, "key", "Return") == "return")
        assert(event(route, "key", "Keypad Enter") == "return")
        assert(event(route, "key", "Escape") == "escape")
        assert(event(route, "key", "Space") == "")
        assert(host.observe(route, "form") == "welcome")
    end
    assert(host.lookup("internal.welcome") == "")
    return nil
end

local protected = {"criminal", "bank", "mainframe", "lan-main-server", "lan-authentication"}

local function check_form(route, target, collection, actions, escape, observation, snapshot)
    assert(host.lookup(route) == target, route)
    assert(host.collection() == collection and host.snapshot() == (snapshot or "") and host.parent() == "")
    for _, action in ipairs(actions) do
        assert(event(route, "action", action) == action)
    end
    assert(event(route, "key", "Return") == "" and event(route, "key", "Escape") == (escape or ""))
    assert(host.observe(route, "form") == (observation or "none"))
end

local function quotes()
    check_form("stock-market.quotes", "hacker-elite:stock-market", "",
               {"apply_filter", "prev", "next", "0", "buy", "sell", "back"}, "", "other")
    return nil
end

local function registration()
    check_dialog("public-server.registration", "agent-registration", "")
    assert(event("public-server.registration", "action", "submit") == "submit")
    for _, route in ipairs({"bank.registration", "bank.registration-confirmation",
                            "stock-market.registration", "stock-market.registration-confirmation"}) do
        assert(host.lookup(route) == "hacker-elite:account-registration")
        assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
        for _, action in ipairs({"submit", "cancel", "continue"}) do
            assert(event(route, "action", action) == action)
        end
        assert(event(route, "key", "Return") == "return")
        assert(event(route, "key", "Keypad Enter") == "return")
        assert(event(route, "key", "Escape") == "" and host.observe(route, "form") == "other")
    end
    return nil
end

local function payment()
    for _, route in ipairs({"bank.payment", "bank.loan-borrowing", "bank.loan-repayment"}) do
        assert(host.lookup(route) == "hacker-elite:bank-transfer")
        assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
        for _, action in ipairs({"focus", "submit", "cancel", "done"}) do
            assert(event(route, "action", action) == action)
        end
        assert(event(route, "key", "Return") == "return")
        assert(event(route, "key", "Keypad Enter") == "return")
        assert(event(route, "key", "Escape") == "escape")
        assert(event(route, "key", "Space") == "" and host.observe(route, "form") == "other")
    end
    return nil
end

local function account_overview()
    check_form("bank.account-overview", "hacker-elite:bank-account", "",
               {"label", "close", "repay", "borrow"}, "escape", "other")
    return nil
end

local function customer_menu()
    check_form("bank.customer-menu", "hacker-elite:bank-menu", "",
               {"account", "statement", "transfer", "loans", "done"}, nil, "other")
    assert(host.adapter() == "")
    for _, operation in ipairs({"bank.account-overview", "bank.statement.read", "bank.payment", "bank.public-menu"}) do
        assert(host.lookup(operation) ~= "" and host.adapter() == operation)
    end
    assert(host.lookup("bank.loan-borrowing") ~= "" and host.adapter() == "")
    return nil
end

local function challenges()
    for _, site in ipairs(protected) do
        check_form(site .. ".challenges", "hacker-elite:remote-challenges", "challenges",
                   {"voice", "password", "cypher", "proceed"})
    end
    assert(host.lookup("internal.challenges") == "" and host.lookup("test.challenges") == "")
    return nil
end

local function public_services()
    check_form("lan.preview", "hacker-elite:lan-preview", "", {})
    assert(event("lan.preview", "key", "Return") == "")
    check_dialog("lan.status", "lan-status", "return")
    check_dialog("lan.radio", "lan-radio", "return")
    check_dialog("service.notice", "service-notice", "return")
    check_dialog("public-server.about", "public-server-about", "return")
    check_dialog("public-server.membership", "public-server-membership", "return")
    check_form("public-server.menu", "hacker-elite:public-server-menu", "", {"about", "register", "back"})
    assert(event("public-server.menu", "key", "Keypad Enter") == "")
    for _, site in ipairs({"company", "internic", "stock-market", "introversion", "andromeda"}) do
        local route = site .. ".public-welcome"
        assert(host.lookup(route) == "hacker-elite:public-welcome")
        assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
        assert(host.observe(route, "form") == "none")
        assert(event(route, "action", "ok") == "ok")
        assert(event(route, "key", "Return") == "return")
        assert(event(route, "key", "Keypad Enter", true) == "return")
        assert(event(route, "key", "Escape") == "")
    end
    for _, site in ipairs({"introversion", "andromeda", "protovision", "plot-personal"}) do
        check_form(site .. ".topic-index", "hacker-elite:topic-index", "", {"topic"})
    end
    check_form("protovision.exercise", "hacker-elite:signal-exercise", "", {"1", "close"})
    for _, route in ipairs({"introversion.topic.field-teams", "andromeda.topic.charter",
                            "protovision.topic.hints", "protovision.topic.briefing"}) do
        assert(host.lookup(route) == "hacker-elite:service-topic")
        assert(event(route, "action", "back") == "back")
        assert(event(route, "key", "Return") == "return" and event(route, "key", "Keypad Enter") == "return")
        assert(event(route, "key", "Escape") == "")
    end
    local mail = "plot-personal.topic.mail"
    assert(host.lookup(mail) == "hacker-elite:personal-mail")
    assert(event(mail, "action", "view 20") == "view 20")
    assert(event(mail, "key", "Return") == "return" and event(mail, "key", "Keypad Enter") == "return")
    for _, route in ipairs({"andromeda.topic.overview", "introversion.topic.charter",
                            "protovision.topic.simulation", "plot-personal.topic.files"}) do
        assert(host.lookup(route) == "")
    end
    local menu = "hacker-elite:public-menu"
    check_form("internic.public-menu", menu, "", {"browse", "admin"})
    check_form("bank.public-menu", menu, "", {"about", "manage"})
    check_form("stock-market.public-menu", menu, "", {"login", "information"})
    for _, site in ipairs({"bank", "internic"}) do
        check_form(site .. ".public-admin", menu, "", {"logs", "exit"})
    end
    assert(host.lookup("bank.public-welcome") == "" and host.lookup("company.public-menu") == "")
    assert(host.lookup("stock-market.public-admin") == "")
    return nil
end

local function contacts()
    local target = "hacker-elite:company-contacts"
    check_form("company.contacts", target, "", {"director", "administrator"})
    check_form("bank.contacts", target, "", {"director", "administrator", "back"}, "escape")
    assert(event("bank.contacts", "key", "Escape", true) == "escape")
    return nil
end

local function phone()
    check_form("phone.call", "hacker-elite:remote-phone", "", {}, nil, nil, "voice-phone")
    return nil
end

local function voice()
    for _, site in ipairs({"bank", "mainframe", "lan-main-server", "computer"}) do
        check_form(site .. ".voice", "hacker-elite:remote-voice", "", {"access"})
    end
    assert(host.lookup("criminal.voice") == "" and host.lookup("internal.voice") == "")
    return nil
end

local function cypher()
    local function check(site)
        check_form(site .. ".cypher", "hacker-elite:remote-cypher", "", {"target", "proceed"})
    end
    for _, site in ipairs(protected) do check(site) end
    check("internal")
    assert(host.lookup("company.cypher") == "" and host.lookup("lan-terminal.cypher") == "")
    return nil
end

local function password()
    for _, site in ipairs({"internic", "introversion", "protovision", "plot-personal", "bank",
                           "lan-main-server", "lan-authentication", "lan-modem", "lan-terminal", "lan-log-server"}) do
        local route = site .. ".password"
        assert(host.lookup(route) == "hacker-elite:remote-password", route)
        assert(host.collection() == "codes" and host.snapshot() == "" and host.parent() == "")
        for _, action in ipairs({"target", "prefill"}) do
            assert(event(route, "action", action) == action)
        end
        assert(event(route, "key", "Return") == "" and event(route, "key", "Escape") == "")
        assert(host.observe(route, "form") == "other")
    end
    assert(host.lookup("test.password") == "")
    return nil
end

local function userid()
    for _, site in ipairs({"internal", "company", "files", "test", "academic", "social-security",
                           "criminal", "mainframe", "bank", "stock-market"}) do
        local route = site .. ".userid"
        assert(host.lookup(route) == "hacker-elite:remote-userid", route)
        assert(host.collection() == "codes" and host.snapshot() == "" and host.parent() == "")
        for _, action in ipairs({"target", "submit", "useridscreen_code 2"}) do
            assert(event(route, "action", action) == action)
        end
        assert(event(route, "key", "Return") == "")
        assert(host.observe(route, "form") == "user-id")
    end
    assert(host.lookup("lan-main-server.userid") == "")
    return nil
end

local function check_menu(operation, action)
    assert(host.lookup(operation) == "hacker-elite:remote-menu")
    assert(host.collection() == "operations" and host.snapshot() == "")
    assert(event(operation, "action", action) == action)
    assert(event(operation, "key", "Keypad Enter") == "return")
    assert(event(operation, "key", "Escape") == "escape")
    assert(host.observe(operation, "form") == "main-menu")
end

local function menu()
    check_menu("internal.menu", "versions")
    check_menu("internal.admin", "exit")
    check_menu("test.menu", "files")
    check_menu("academic.menu", "records")
    check_menu("criminal.menu", "security")
    check_menu("mainframe.menu", "files")
    check_menu("lan-main-server.menu", "logs")
    check_menu("social-security.menu", "logs")
    check_menu("company.menu", "records")
    check_menu("company.admin", "console")
    check_menu("stock-market.menu", "quotes")
    check_menu("stock-market.admin", "exit")
    for _, route in ipairs({"test.admin", "criminal.admin", "mainframe.admin", "lan-main-server.admin",
                            "academic.admin", "social-security.admin", "bank.menu", "test.security"}) do
        assert(host.lookup(route) == "", route)
        assert(host.collection() == "" and host.snapshot() == "" and host.parent() == "")
    end
    return nil
end

local function security()
    for _, site in ipairs({"internal", "company", "criminal"}) do
        local route = site .. ".security"
        assert(host.lookup(route) == "hacker-elite:remote-security")
        assert(host.collection() == "devices" and host.snapshot() == "")
        assert(host.parent() == (site == "criminal" and "main" or "administration"))
        assert(event(route, "key", "Escape") == "escape")
        assert(event(route, "action", "2") == "2")
        assert(host.observe(route, "form") == "main-menu")
    end
    return nil
end

local function remote()
    local operation = "help.read"
    assert(host.lookup(operation) == "hacker-elite:help")
    assert(host.collection() == "")
    assert(host.lookup("unregistered") == "")
    assert(event(operation, "action", "mail") == "mail")
    assert(event(operation, "key", "Return") == "return")
    assert(event(operation, "key", "Keypad Enter") == "return")
    assert(event(operation, "key", "Escape") == "escape")
    assert(event(operation, "key", "Space") == "")
    assert(host.observe(operation, "root") == "help-root")
    assert(host.observe(operation, "menu") == "help-menu")
    assert(host.observe(operation, "document") == "help-document")

    assert(host.lookup("news.read") == "hacker-elite:news")
    assert(host.collection() == "news")
    assert(event("news.read", "action", "refresh") == "refresh")
    assert(event("news.read", "key", "Escape") == "escape")
    assert(host.observe("news.read", "list") == "none")

    report("campaign.versions.read", "hacker-elite:campaign-versions", "campaign.versions", "close")
    report("rankings.read", "hacker-elite:agent-rankings", "rankings", "exit")
    assert(host.lookup(operation) == "hacker-elite:help")
    assert(host.collection() == "" and host.snapshot() == "")
    return nil
end

local function checkout(key, ignored)
    local operation = "software.purchase"
    assert(host.lookup(operation) == "hacker-elite:software-market")
    assert(host.collection() == "software" and host.snapshot() == "")
    assert(event(operation, "action", "choose") == "choose")
    assert(event(operation, "key", "Escape", true) == "escape")
    assert(event(operation, "key", "Escape") == "escape")
    assert(event(operation, "key", key) == "return")
    assert(event(operation, "key", ignored) == "")
    assert(host.observe(operation, "list") == "software-sales")
end

local function missions()
    local operation = "missions.list"
    assert(host.lookup(operation) == "hacker-elite:mission-board")
    assert(host.collection() == "missions" and host.snapshot() == "")
    for _, action in ipairs({"select", "accept", "contact", "refresh"}) do
        assert(event(operation, "action", action) == action)
    end
    assert(event(operation, "key", "Escape") == "escape")
    assert(event(operation, "key", "Return") == "return")
    assert(host.observe(operation, "list") == "mission-board")

    operation = "missions.contact"
    assert(host.lookup(operation) == "hacker-elite:mission-contact")
    assert(host.collection() == "replies" and host.snapshot() == "")
    assert(event(operation, "action", "refuse") == "refuse")
    assert(event(operation, "key", "Escape") == "")
    assert(event(operation, "key", "Return") == "")
    assert(host.observe(operation, "form") == "none")
    return nil
end

local function gateways()
    check_dialog("login", "login", "")
    check_dialog("profile.loading", "profile-loading", "")
    check_dialog("profile.feedback", "profile-feedback", "")
    check_dialog("loading.controls", "loading-controls", "")
    check_dialog("onboarding.connect", "initial-loading", "")
    check_dialog("gateway.startup", "gateway-boot", "")
    check_dialog("gateway.connect", "gateway-connection", "")
    check_dialog("gateway.select", "gateway-selection", "")
    check_dialog("gateway.selected", "gateway-explanation", "return")
    assert(event("gateway.select", "action", "london") == "london")
    local operation = "gateway.exchange"
    assert(host.lookup(operation) == "hacker-elite:gateway-catalogue")
    assert(host.collection() == "gateways" and host.snapshot() == "")
    assert(event(operation, "action", "upgrade") == "upgrade")
    assert(event(operation, "action", "cancel") == "cancel")
    assert(event(operation, "key", "Escape") == "escape")
    assert(event(operation, "key", "Keypad Enter") == "return")
    assert(host.observe(operation, "list") == "gateway-catalogue")
    assert(host.observe(operation, "form") == "gateway-catalogue")
    return nil
end

local function hardware()
    local operation = "hardware.purchase"
    assert(host.lookup(operation) == "hacker-elite:hardware-market")
    assert(host.collection() == "hardware" and host.snapshot() == "")
    assert(event(operation, "action", "cpu") == "cpu")
    assert(event(operation, "key", "Escape", true) == "")
    assert(event(operation, "key", "Escape") == "escape")
    assert(event(operation, "key", "Return") == "")
    assert(host.observe(operation, "selector") == "none")
    assert(host.observe(operation, "list") == "none")
    return nil
end

local function market()
    checkout("Return", "Space")
    return nil
end

local function shop()
    checkout("Space", "Return")
    return nil
end

return {
    cases = cases, loading = loading, gateway_dialogs = gateway_dialogs, gateway_notices = gateway_notices,
    links = links, records = records, console = console,
    sparse_lists = sparse_lists, connect = connect, welcome = welcome, userid = userid, password = password,
    menu = menu, security = security, challenges = challenges, cypher = cypher, voice = voice, phone = phone,
    quotes = quotes, registration = registration, payment = payment,
    account_overview = account_overview, customer_menu = customer_menu,
    public_services = public_services, contacts = contacts, remote = remote,
    hardware = hardware, gateways = gateways, missions = missions, market = market, shop = shop,
}
