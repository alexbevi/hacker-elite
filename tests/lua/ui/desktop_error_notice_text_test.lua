-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:desktop-error-notice-text"
local title = "hacker-elite:ui.action.failed.title"

local function cases()
    host.test("save_notice", target, "")
    host.test("clock_notice", target, "")
    host.test("action_notice", target, "")
    return nil
end

local function save_notice()
    host.expect_strings("notice", title, "hacker-elite:desktop.logoff.failed")
    assert(host.step_text("handle", "save", "HE-41") == "notice")
    return nil
end

local function clock_notice()
    host.expect_strings("notice", title, "hacker-elite:desktop.clock.failed")
    assert(host.step_text("handle", "clock", "") == "notice")
    return nil
end

local function action_notice()
    host.expect_strings("notice", title, "hacker-elite:ui.action.failed.body")
    assert(host.step_text("handle", "dialler", "") == "notice")
    return nil
end

return { cases = cases, save_notice = save_notice, clock_notice = clock_notice, action_notice = action_notice }
