-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("remote", "hacker-elite:entry", "")
    host.test("market", "hacker-elite:entry", "")
    host.test("shop", "hacker-elite:entry", "shop")
    return nil
end

local function report(operation, target, snapshot, exit)
    assert(host.lookup(operation) == target)
    assert(host.collection() == "" and host.snapshot() == snapshot)
    assert(host.event(operation, "action", exit, 0, 0) == exit)
    assert(host.event(operation, "key", "Escape", 0, 0) == "escape")
    assert(host.event(operation, "key", "Return", 0, 0) == "return")
    assert(host.observe(operation, "form") == "main-menu")
end

local function remote()
    local operation = "help.read"
    assert(host.lookup(operation) == "hacker-elite:help")
    assert(host.collection() == "")
    assert(host.lookup("unregistered") == "")
    assert(host.event(operation, "action", "mail", 0, 0) == "mail")
    assert(host.event(operation, "key", "Return", 0, 0) == "return")
    assert(host.event(operation, "key", "Keypad Enter", 0, 0) == "return")
    assert(host.event(operation, "key", "Escape", 0, 0) == "escape")
    assert(host.event(operation, "key", "Space", 0, 0) == "")
    assert(host.observe(operation, "root") == "help-root")
    assert(host.observe(operation, "menu") == "help-menu")
    assert(host.observe(operation, "document") == "help-document")

    assert(host.lookup("news.read") == "hacker-elite:news")
    assert(host.collection() == "news")
    assert(host.event("news.read", "action", "refresh", 0, 0) == "refresh")
    assert(host.event("news.read", "key", "Escape", 0, 0) == "escape")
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
    assert(host.event(operation, "action", "choose", 0, 0) == "choose")
    assert(host.event(operation, "key", "Escape", 0, 0) == "escape")
    assert(host.event(operation, "key", key, 0, 0) == "return")
    assert(host.event(operation, "key", ignored, 0, 0) == "")
    assert(host.observe(operation, "list") == "software-sales")
end

local function market()
    checkout("Return", "Space")
    return nil
end

local function shop()
    checkout("Space", "Return")
    return nil
end

return { cases = cases, remote = remote, market = market, shop = shop }
