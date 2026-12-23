-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("navigation", "hacker-elite:news", "")
    host.test("refresh", "hacker-elite:news", "")
    host.test("replacement", "hacker-elite:news", "guide")
    return nil
end

local function navigation()
    local initial = host.open()
    assert(initial == "0")
    local state = host.input(initial, "move", false, 1, 12)
    assert(state == "1")
    assert(host.input(state, "move", true, 5, 12) == "2")
    state = host.input(state, "move", false, 2, 12)
    assert(host.input(state, "move", false, 3, 12) == state)
    assert(host.input(state, "read", false, 10, 12) == state)
    assert(host.command() == "select" and host.argument() == "12")
    assert(host.input(initial, "read", false, 11, 12) == "")
    assert(host.command() == "")
    assert(host.input(initial, "return", true, 0, 12) == "")
    assert(host.input(initial, "escape", false, 0, 12) == initial)
    assert(host.command() == "close")
    return nil
end

local function refresh()
    local state = host.input(host.open(), "move", true, 2, 12)
    for _, count in ipairs({12, 13, 12}) do
        assert(host.input(state, "refresh", true, 0, count) == "2")
        assert(host.command() == "")
    end
    assert(host.input(state, "refresh", false, 0, 11) == "1")
    for _, count in ipairs({10, 1, 0, -1}) do
        assert(host.input(state, "refresh", false, 0, count) == "0")
    end
    return nil
end

local function replacement()
    local state = host.open()
    assert(host.input(state, "escape", false, 0, 12) == "")
    assert(host.input(state, "choose", false, 1, 12) == state)
    assert(host.command() == "select" and host.argument() == "2")
    local scrolled = host.input(state, "scroll", false, 1, 12)
    assert(host.input(scrolled, "choose", false, 2, 12) == scrolled)
    assert(host.command() == "select" and host.argument() == "2")
    assert(host.input(scrolled, "refresh", true, 0, 2) == "0")
    assert(host.input(state, "return", false, 0, 12) == state)
    assert(host.command() == "close")
    return nil
end

return { cases = cases, navigation = navigation, refresh = refresh, replacement = replacement }
