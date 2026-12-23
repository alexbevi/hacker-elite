-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("navigation", "hacker-elite:news", "")
    host.test("replacement", "hacker-elite:news", "guide")
    return nil
end

local function navigation()
    local initial = host.open()
    assert(initial == "0")
    local state = host.input(initial, "move", false, 5, 12)
    assert(state == "2")
    assert(host.input(state, "read", false, 10, 12) == state)
    assert(host.command() == "select" and host.argument() == "12")
    assert(host.input(state, "refresh", false, 0, 11) == "1")
    assert(host.input(state, "refresh", false, 0, -1) == "0")
    assert(host.input(initial, "read", false, 11, 12) == "")
    assert(host.command() == "")
    assert(host.input(initial, "return", true, 0, 12) == "")
    assert(host.input(initial, "escape", false, 0, 12) == initial)
    assert(host.command() == "close")
    return nil
end

local function replacement()
    local state = host.open()
    assert(host.input(state, "escape", false, 0, 12) == "")
    assert(host.input(state, "choose", false, 1, 12) == state)
    assert(host.command() == "select" and host.argument() == "2")
    assert(host.input(state, "return", false, 0, 12) == state)
    assert(host.command() == "close")
    return nil
end

return { cases = cases, navigation = navigation, replacement = replacement }
