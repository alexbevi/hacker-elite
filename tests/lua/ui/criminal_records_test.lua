-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
    host.test("scan", "hacker-elite:criminal-records", "")
    host.test("actions", "hacker-elite:criminal-records", "")
    return nil
end

local function scan()
    local state = "record"
    assert(host.transition(state, "scan-delay") == state)
    assert(host.command() == "delay" and host.argument() == "101")

    local names = {"admin", "readwrite", "Ada", "readonly", "Agent"}
    for ordinal, name in ipairs(names) do
        host.stub_index_text("record_name", ordinal, name)
    end
    host.expect_integer_flag("select_record", 3, true)
    assert(host.step_selection("handle", state, "scan", 0, #names, "AGENT") == state)
    host.expect_integer_flag("select_record", 5, true)
    assert(host.step_selection("handle", state, "scan", 3, #names, "AGENT") == state)
    host.expect_integer_flag("select_record", 5, false)
    assert(host.step_selection("handle", state, "scan", 5, #names, "AGENT") == state)
    host.expect_integer_flag("select_record", 0, false)
    assert(host.step_selection("handle", state, "scan", 5, #names, "Agent Smith") == state)
    host.expect_integer_flag("select_record", 0, false)
    assert(host.step_selection("handle", state, "scan", 0, 0, "Agent") == state)
    return nil
end

local function actions()
    local search = host.open()
    assert(search == "search")
    assert(host.transition(search, "search") == "record" and host.command() == "")
    assert(host.transition(search, "add") == "" and host.command() == "")
    assert(host.transition(search, "escape") == "closed" and host.command() == "")
    local state = "record"
    assert(host.transition(state, "close") == "closed" and host.command() == "")
    assert(host.select_page(state, "photo", "7", "") == state)
    assert(host.command() == "image" and host.argument() == "photos/image7.tif")
    for _, action in ipairs({"add", "clear", "arrest"}) do
        assert(host.transition(state, action) == state and host.command() == action)
    end
    assert(host.select_page(state, "feedback", "arrest-denied", "") == state)
    assert(host.command() == "notice" and host.argument() == "hacker-elite:remote.criminal.arrest.denied")
    assert(host.transition(state, "unmapped") == "" and host.command() == "")
    return nil
end

return { cases = cases, scan = scan, actions = actions }
