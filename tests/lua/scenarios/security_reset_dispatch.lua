-- SPDX-License-Identifier: GPL-3.0-or-later

local period = 28800
local function event(queue, slot)
    return queue .. "/events/" .. slot
end

local function check_successor(queue, slot, deadline, sequence, registered)
    local path = event(queue, slot)
    assert(host.value(path .. "/kind") == "pack-stateless", path)
    assert(tonumber(host.value(path .. "/date")) == deadline, path)
    assert(tonumber(host.value(path .. "/sequence")) == sequence, path)
    assert(host.value(path .. "/pack/owner") == (registered and "org.example.flow" or "hacker-elite"), path)
    assert(host.value(path .. "/pack/name") == (registered and "alternate-sweep" or "security-reset"), path)
    assert(host.value(path .. "/pack/payload") == "", path)
end

local function check_queue(before, after, deadlines, registered)
    local prior = before .. "/queue"
    local current = after .. "/queue"
    local sequence = tonumber(host.value(prior .. "/next_sequence"))
    local count = host.size(prior .. "/events")
    assert(host.size(current .. "/events") == count, after)
    assert(tonumber(host.value(current .. "/next_sequence")) == sequence + #deadlines, after)

    if #deadlines == 1 then
        assert(host.equal(event(prior, 1), event(current, 0)), after)
        check_successor(current, 1, deadlines[1], sequence)
    else
        check_successor(current, 0, deadlines[1], sequence)
        check_successor(current, 1, deadlines[2], sequence + 1, registered)
    end
    for slot = 2, count - 1 do
        assert(host.equal(event(prior, slot), event(current, slot)), after)
    end
    for _, field in ipairs({"records", "mission_due_enabled", "pending_plot", "pending_plots"}) do
        local old = prior .. "/" .. field
        local new = current .. "/" .. field
        assert(host.exists(old) == host.exists(new), new)
        assert(not host.exists(old) or host.equal(old, new), new)
    end
end

local function check_sweep(path, expectation)
    assert(host.equal(path .. "/seed", "/expected/" .. expectation .. "/seed"), path)
    assert(host.equal(path .. "/password", "/expected/" .. expectation .. "/password"), path)
end

local function check_unchanged(path, before)
    assert(host.value(path .. "/computer_unchanged") == "true", path)
    assert(host.equal(path .. "/seed", before .. "/seed"), path)
end

local function check_pair(root, staggered)
    local before = root .. "/before"
    local equal = root .. "/equal"
    local first = root .. "/first"
    local final = root .. "/final"
    local due = tonumber(host.value(root .. "/due"))

    check_unchanged(equal, before)
    assert(host.equal(equal .. "/queue", before .. "/queue"), equal)
    if staggered then
        check_queue(before, first, {due + period})
        check_sweep(first, "default")
        assert(host.value(first .. "/enabled") == "true")
        check_queue(first, final, {due + 1 + period})
    else
        check_queue(before, final, {due + period, due + period})
    end
    check_sweep(final, "default")
    assert(host.value(final .. "/enabled") == "true")
    local restored = root .. "/restored"
    local saves = staggered and 3 or 2
    assert(host.size(restored) == saves)
    for i = 0, saves - 1 do
        assert(host.value(restored .. "/" .. i) == "true", restored)
    end
end

local function check_replacements()
    local before = "/tied/before"
    local due = tonumber(host.value("/tied/due"))
    local replay = "/tied/replays/"
    local legacy = replay .. "reset-handler-legacy"
    local defer = replay .. "reset-handler-defer"
    assert(host.value(legacy .. "/same_world_as_default") == "true", legacy)
    assert(host.value(legacy .. "/checkpoint_unchanged") == "true", legacy)
    check_unchanged(defer, before)
    check_queue(before, defer, {due + period + 45, due + period + 45})
    assert(host.value(defer .. "/checkpoint_unchanged") == "true", defer)

    for _, provider in ipairs({"reset-handler-selected", "reset-compat-immediate",
                               "reset-compat-staged", "reset-handler-registered"}) do
        local path = replay .. provider
        local registered = provider == "reset-handler-registered"
        check_sweep(path, "selected")
        check_queue(before, path, {due + 9, due + 9}, registered)
        assert(host.value(path .. "/checkpoint_unchanged") == "true", path)
        if registered then
            assert(host.value(path .. "/save_round_trip") == "true", path)
        end
    end

    for _, provider in ipairs({"reset-handler-error", "reset-handler-incomplete",
                               "reset-handler-selected-failure", "reset-compat-bad-cadence",
                               "reset-compat-flow-incomplete", "reset-compat-flow-failed",
                               "reset-handler-registered"}) do
        local path = "/tied/rejected/" .. provider
        assert(host.value(path .. "/rejected") == "true", path)
        assert(host.value(path .. "/world_unchanged") == "true", path)
        assert(host.value(path .. "/checkpoint_unchanged") == "true", path)
    end
end

local function run()
    check_pair("/tied", false)
    check_pair("/staggered", true)
    check_replacements()
    return nil
end

return {run = run}
