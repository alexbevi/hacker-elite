-- SPDX-License-Identifier: GPL-3.0-or-later

local default_title = "Action failed"
local generic_body = "Check the enabled content packs, then restart the game."
local default_bodies = {
    save = "Your session could not be saved. Close this message and try logging off again. The desktop remains open.",
    clock = "Game time has stopped. Log off to save the current session.",
}
local custom_bodies = {
    save = "Pack says the session could not be saved.",
    clock = "Pack says the clock has stopped.",
}

local function run(mode)
    local custom = mode == "error-notices-custom-text"
    local rejected = mode == "error-notices-rejected-text" or mode == "error-notices-unrenderable-text"
    local deferred = mode == "error-notices-deferred"
    local unavailable = mode == "error-notices-unavailable"
    local clock_first = deferred or mode == "error-notices-clock-first"

    if mode == "error-notices-invalid" then
        assert(host.error() == "hacker-elite:desktop-error-notices: Invalid Desktop error notice order; using recovery order")
    else
        assert(host.error() == "")
    end

    host.open()
    host.block(1001)
    host.clock_failure(1002)
    host.save_failure(1003, 41)
    host.save_failure(1004, 42)
    host.click(1005, "hud_sendmail")
    assert(host.visible() and not host.has_control("sendmail_to"))
    host.update(20000)
    assert(host.body() == default_title and host.reference() == "")
    host.close()

    if deferred then
        host.clock_failure(20000)
        assert(not host.visible() and host.error() == "", "Deferral must leave both notices queued")
    end

    local function check_notice(kind, now)
        host.update(now)
        assert(host.visible())
        host.update(now + 20000)
        local bodies = custom and custom_bodies or default_bodies
        assert(host.title() == (custom and "Pack error" or default_title))
        assert(host.body() == (rejected and generic_body or bodies[kind]))
        assert(host.reference() == (kind == "save" and "HE-41" or ""))
        local error = host.error()
        if rejected then
            assert(error == "hacker-elite:desktop-error-notice-text: Error notice text could not be shown")
        elseif unavailable and kind == "save" then
            assert(error == "hacker-elite:desktop-error-notice-selection: Invalid Desktop error notice selection; using notice order")
        else
            assert(error == "")
        end
        host.close()
    end

    check_notice(clock_first and "clock" or "save", 20001)
    check_notice(clock_first and "save" or "clock", 40002)
    host.clock_failure(60003)
    host.update(60004)
    assert(not host.visible() and host.error() == "")
    return nil
end

return { run = run }
