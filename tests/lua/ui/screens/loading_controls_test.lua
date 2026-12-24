-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    local target = "hacker-elite:loading-controls"
    host.test("running", target, "")
    host.test("recovery", target, "")
    host.test("replacement", target, "relay")
    return nil
end

local function key(stage, name, repeat_event)
    return host.event(stage, "key", name, 0, 0, repeat_event or false)
end

local function click(stage, action)
    return host.event(stage, "action", action, 0, 0, false)
end

local function back(operation)
    host.expect_label("button", "hacker-elite:onboarding.return.label", "hacker-elite:onboarding.return.tooltip",
                      864, 10, 150, 20)
    return host.layout("open", operation)
end

local function running()
    for _, operation in ipairs({"onboarding.connect", "gateway.connect", "gateway.startup"}) do
        assert(click("running", back(operation)) == "return")
    end
    assert(key("running", "Return") == "")
    assert(key("running", "Keypad Enter") == "")
    assert(click("running", "again") == "")
    return nil
end

local function recovery()
    local leave = back("gateway.connect")
    local function check(stage, tip)
        host.expect_label("button", "hacker-elite:gateway.completion.retry", tip, 270, 380, 100, 20)
        local retry = host.layout("compose", stage)
        assert(click(stage, retry) == "retry")
        assert(click(stage, leave) == "return")
        assert(key(stage, "Return") == "retry")
        assert(key(stage, "Keypad Enter", true) == "retry")
        assert(key(stage, "Escape") == "")
    end
    check("completion", "hacker-elite:gateway.completion.retry-tooltip")
    check("startup", "hacker-elite:session.open.retry-tooltip")
    return nil
end

local function replacement()
    host.expect_label("button", "hacker-elite:login.new-user.label", "hacker-elite:onboarding.return.tooltip",
                      60, 60, 140, 24)
    assert(click("running", host.layout("open", "gateway.startup")) == "return")
    assert(key("startup", "Space") == "retry")
    assert(key("startup", "Space", true) == "")
    assert(key("startup", "Return") == "")
    return nil
end

return { cases = cases, running = running, recovery = recovery, replacement = replacement }
