-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("remote", "hacker-elite:entry", "")
    return nil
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

    local report = "campaign.versions.read"
    assert(host.lookup(report) == "hacker-elite:campaign-versions")
    assert(host.collection() == "" and host.snapshot() == "campaign.versions")
    assert(host.event(report, "action", "close", 0, 0) == "close")
    assert(host.event(report, "key", "Escape", 0, 0) == "escape")
    assert(host.event(report, "key", "Return", 0, 0) == "return")
    assert(host.observe(report, "form") == "main-menu")
    assert(host.lookup(operation) == "hacker-elite:help")
    assert(host.collection() == "" and host.snapshot() == "")
    return nil
end

return { cases = cases, remote = remote }
