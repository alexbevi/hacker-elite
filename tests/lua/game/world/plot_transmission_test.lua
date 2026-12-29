-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:world.plot-transmission"

local function cases()
    for _, name in ipairs({"idle", "tracing", "reached"}) do
        host.test(name, target, "")
    end
    return nil
end

local function expect_spread(tracing, cursor, running_systems, first, second)
    host.stub_count("computer_count", 2)
    for slot = 1, 2 do
        host.stub_index_integer("computer_index", slot, slot)
        host.stub_index_string("computer_name", slot, "Machine " .. slot)
        host.stub_index_integer("computer_type", slot, slot * 2)
        host.stub_index_string("computer_company", slot, "Fixture")
        host.stub_index_flag("available", slot, true)
        host.stub_index_flag("clean", slot, true)
        host.stub_index_integer("system_count", slot, 2)
        host.stub_index_integer("running_systems", slot, running_systems[slot])
    end

    host.expect_binary_integer("random", 0, 0x7fffffff, 0)
    host.expect_binary_integer("random", 0, 0x7fffffff, 0x7fffffff)
    host.expect_integer_flag("attempt", 1, first)
    host.expect_integer_flag("attempt", 2, second)
    host.spread_facts(tracing, cursor, 3)
    return nil
end

local function idle()
    return expect_spread(false, 3, {2, 2}, true, true)
end

local function tracing()
    return expect_spread(true, 2, {1, 2}, true, false)
end

local function reached()
    return expect_spread(true, 3, {1, 0}, false, false)
end

return {cases = cases, idle = idle, tracing = tracing, reached = reached}
