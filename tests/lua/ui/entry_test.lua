-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("remote", "hacker-elite:entry", "")
    return nil
end

local function remote()
    local operation = "help.read"
    assert(host.lookup(operation) == "hacker-elite:help")
    assert(host.lookup("unregistered") == "")
    assert(host.event(operation, "action", "mail", 0, 0) == "mail")
    assert(host.event(operation, "key", "Return", 0, 0) == "return")
    assert(host.event(operation, "key", "Keypad Enter", 0, 0) == "return")
    assert(host.event(operation, "key", "Escape", 0, 0) == "escape")
    assert(host.event(operation, "key", "Space", 0, 0) == "")
    assert(host.observe(operation, "root") == "help-root")
    assert(host.observe(operation, "menu") == "help-menu")
    assert(host.observe(operation, "document") == "help-document")
    return nil
end

return { cases = cases, remote = remote }
