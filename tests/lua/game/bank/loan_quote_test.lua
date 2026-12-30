-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
    host.test("steps", "hacker-elite:bank.loan-quote", "")
    return nil
end

local function steps()
    for _, example in ipairs({{0, 0}, {99, 0}, {100, 100}, {149, 100}, {2147483647, 2147483600}}) do
        assert(host.compose(example[1]) == example[2])
    end
    assert(host.allows(100, 101, true))
    assert(not host.allows(101, 101, true))
    assert(host.allows(100, 101, false))
    assert(host.allows(101, 101, false))
    assert(not host.allows(99, 101, false))
    return nil
end

return {cases = cases, steps = steps}
