-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("navigation", "hacker-elite:help", "")
    host.test("actions", "hacker-elite:help", "")
    host.test("replacement", "hacker-elite:help", "guide")
    return nil
end

local function navigation()
    local root = host.open()
    assert(root == "20")
    assert(host.handle(root, "return", true) == "")
    local first = host.handle(root, "1", true)
    local second = host.handle(root, "2", true)
    assert(first == "40" and second == "21")
    local tools = host.handle(first, "2", true)
    assert(tools == "42" and host.handle(second, "6", true) == "48")
    assert(host.handle(tools, "escape", true) == "")
    assert(host.handle(tools, "return", false) == tools)
    assert(host.handle(tools, "return", true) == first)
    assert(host.handle(tools, "back", false) == first)
    assert(host.handle(second, "8", true) == root)
    return nil
end

local function actions()
    assert(host.handle("42", "mail", true) == "42")
    assert(host.command() == "document.mail" and host.argument() == "getting-started.tools")
    assert(host.handle("42", "return", true) == "40")
    assert(host.command() == "")
    assert(host.handle("20", "5", true) == "20")
    assert(host.command() == "close" and host.argument() == "")
    return nil
end

local function replacement()
    assert(host.open() == "guide")
    assert(host.handle("guide", "read", true) == "read")
    assert(host.handle("read", "escape", true) == "read")
    assert(host.command() == "close")
    return nil
end

return { cases = cases, navigation = navigation, actions = actions, replacement = replacement }
