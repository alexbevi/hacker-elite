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

local function reload()
    host.open()
    local header = host.control("hud_location")
    host.block(1001)
    host.save_failure(1002, 41)
    host.save_failure(1003, 42)
    host.clock_failure(1004)
    host.close()

    local before = host.record()
    host.reload("accepted", 1005)
    local diagnostic = host.error()
    assert(not host.visible() and diagnostic == "", diagnostic)
    assert(host.control("hud_location") == header and host.record() == before)

    host.update(1006)
    assert(host.visible(), "Reload lost the queued clock notice")
    host.update(21006)
    assert(host.title() == "Reloaded notices" and host.body() == "Reloaded clock warning.",
        host.title() .. ": " .. host.body())
    diagnostic = host.error()
    assert(host.reference() == "" and diagnostic == "", diagnostic)
    host.close()

    before = host.record()
    host.reload("rejected", 21007)
    diagnostic = host.error()
    local selector_error = "desktop.reload: hacker-elite:desktop-error-notice-selection"
    assert(host.visible() and diagnostic:sub(1, #selector_error) == selector_error, diagnostic)
    assert(host.control("hud_location") == header and host.record() == before)
    host.close()

    host.update(21008)
    assert(host.visible(), "Rejected reload lost the remaining save notice")
    host.update(41008)
    assert(host.title() == "Reloaded notices" and host.body() == "Reloaded save warning.",
        host.title() .. ": " .. host.body())
    diagnostic = host.error()
    assert(host.reference() == "HE-41" and diagnostic == "", diagnostic)
    host.close()
    host.update(41009)
    assert(not host.visible() and host.error() == "")
    return nil
end

local function run(mode)
    if mode == "error-notices-reload" then return reload() end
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
