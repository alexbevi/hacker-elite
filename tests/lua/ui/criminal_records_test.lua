-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
    host.test("scan", "hacker-elite:criminal-records", "")
    host.test("actions", "hacker-elite:criminal-records", "")
    return nil
end

local function scan()
    local state = host.open()
    assert(host.transition(state, "scan-delay") == state)
    assert(host.command() == "delay" and host.argument() == "101")
    assert(host.select_page(state, "compare", "AGENT", "Agent") == state)
    assert(host.command() == "match")
    assert(host.select_page(state, "compare", "ANN", "Anna") == state)
    assert(host.command() == "advance")
    return nil
end

local function actions()
    local state = host.open()
    assert(host.select_page(state, "photo", "7", "") == state)
    assert(host.command() == "image" and host.argument() == "photos/image7.tif")
    for _, action in ipairs({"search", "add", "clear", "arrest", "close"}) do
        assert(host.transition(state, action) == state and host.command() == action)
    end
    assert(host.select_page(state, "feedback", "arrest-denied", "") == state)
    assert(host.command() == "notice" and host.argument() == "hacker-elite:remote.criminal.arrest.denied")
    assert(host.transition(state, "unmapped") == "" and host.command() == "")
    return nil
end

return { cases = cases, scan = scan, actions = actions }
