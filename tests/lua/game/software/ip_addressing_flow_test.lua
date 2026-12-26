-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    local target = "hacker-elite:tools.ip-addressing-flow"
    host.test("lookup_entry", target, "")
    host.test("lookup_result", target, "")
    host.test("probe", target, "")
    return nil
end

local function lookup_entry()
    host.expect_string_two_integers("transition", "pending", 0, -1)
    host.go("input", 0, -1, -1)
    assert(host.poll("input", 0, -1, -1) == "wait")
    assert(host.poll("pending", 0, -1, -1) == "resolve")
    return nil
end

local function lookup_result()
    host.expect_count("seconds", 20)
    host.expect_string_two_integers("transition", "result", 20, -1)
    host.complete("resolve", 0, -1)
    host.expect_count("seconds", 25)
    assert(host.poll("result", 20, -1, -1) == "wait")
    host.expect_count("seconds", 26)
    assert(host.poll("result", 20, -1, -1) == "clear")

    host.expect_string_two_integers("transition", "input", 20, -1)
    host.complete("clear", 20, -1)
    host.expect_string_two_integers("transition", "input", 20, -1)
    host.go("result", 20, -1, -1)
    return nil
end

local function probe()
    host.expect_count("seconds", 20)
    host.expect_string_two_integers("transition", "pending", 0, 22)
    host.go("input", 0, -1, 2)
    host.expect_count("seconds", 21)
    assert(host.poll("pending", 0, 22, 0) == "wait")
    host.expect_count("seconds", 22)
    assert(host.poll("pending", 0, 22, 0) == "resolve")

    host.expect_count("seconds", 23)
    host.expect_string_two_integers("transition", "result", 23, 22)
    host.complete("resolve", 0, 22)
    host.expect_count("seconds", 23)
    assert(host.poll("result", 23, 22, 0) == "wait")
    host.expect_count("seconds", 24)
    assert(host.poll("result", 23, 22, 0) == "clear")
    return nil
end

return {cases = cases, lookup_entry = lookup_entry, lookup_result = lookup_result, probe = probe}
