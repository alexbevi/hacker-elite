-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
    host.test("initial", "hacker-elite:initial-loading", "")
    host.test("measured", "hacker-elite:initial-loading", "")
    host.test("gateway", "hacker-elite:gateway-connection", "")
    host.test("late", "hacker-elite:gateway-connection", "")
    host.test("replacement", "hacker-elite:gateway-connection", "relay")
    return nil
end

local function advance(phase, now)
    return host.step("handle", phase, now, false)
end

local function play(name)
    host.expect_string_integer("play", name .. ".wav", 25)
end

local function caption(id, key, duration)
    host.expect_measured(key, false)
    host.expect_caption("caption", id, key, 654, 738, 370, 20, duration)
end

local function dial(prefixes, digits, initial)
    host.expect_integers("keypad", 400, 170)
    local phase = "keypad"
    for i, prefix in ipairs(prefixes) do
        host.expect_string_integer("highlight", prefix, digits[i])
        play(digits[i])
        host.expect_integer("wait", 109)
        phase = advance(phase, i * 110)
    end
    host.expect_bound("start_key", "x", 330)
    host.expect_bound("start_key", "y", 220)
    host.expect_bound("start_key", "w", 32)
    host.expect_bound("start_key", "h", 32)
    host.expect_bound("start_lock", "x", 450)
    host.expect_position("diagonal", "start_link", 354, 244, 104)
    if initial then
        caption("firsttimeloading_text", "hacker-elite:onboarding.loading.acknowledging", 800)
        play("ringout")
        host.expect_integer("wait", 900)
    else
        caption("gatewayconnecting_text", "hacker-elite:gateway.connection.acknowledging", 700)
        host.expect_integer("wait", 3500)
    end
    host.expect_call("hide_keypad")
    local complete = advance(phase, (#prefixes + 1) * 110)
    if initial then play("phonepickup") end
    host.expect_call("finish")
    assert(advance(complete, 9000) == "")
    return nil
end

local function initial()
    host.expect_label("label", "firsttimeloading_text", "", 654, 738, 370, 20)
    for _, name in ipairs({"newmail", "ringout", "phonepickup", 1, 2, 3, 4, 5, 6, 7, 8, 9}) do
        host.expect_text("cache", name .. ".wav")
    end
    host.expect_integer("wait", 2000)
    local phase = host.step("compose", host.open(), 0, false)
    caption("firsttimeloading_text", "hacker-elite:onboarding.loading.connecting", 1500)
    host.expect_integer("wait", 1500)
    advance(phase, 2001)
    return dial({"2", "23", "234", "234.7", "234.77", "234.773", "234.773.0.6", "234.773.0.66",
                 "234.773.0.666"}, {2, 3, 4, 7, 7, 3, 6, 6, 6}, true)
end

local function measured()
    local key = "hacker-elite:onboarding.loading.connecting"
    host.expect_measured(key, true)
    host.expect_caption("caption", "firsttimeloading_text", key, 10, 738, 1004, 20, 1500)
    host.expect_integer("wait", 1500)
    assert(advance("connecting", 2001) == "localhost")
    return nil
end

local function gateway()
    return dial({"1", "12", "127", "127.0.0.1"}, {1, 2, 7, 1}, false)
end

local function late()
    host.expect_bound("start_target", "x", 640)
    assert(advance("arrival", 5000) == "")
    host.expect_integers("keypad", 400, 170)
    host.expect_integer("wait", 9)
    local phase = advance("keypad", 100)
    host.expect_string_integer("highlight", "1", 1)
    play(1)
    host.expect_integer("wait", 109)
    advance(phase, 10000)
    return nil
end

local function replacement()
    host.expect_text("remove", "beam")
    host.expect_call("finish")
    assert(advance("ready", 8) == "")
    return nil
end

return { cases = cases, initial = initial, measured = measured, gateway = gateway, late = late, replacement = replacement }
