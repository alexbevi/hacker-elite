-- SPDX-License-Identifier: GPL-3.0-or-later
local function leave_form()
    host.draw()
    host.click("leave", 200)
    assert(host.screen() == "login" and host.first_time() == "returning")
end

local function empty()
    assert(host.screen() == "welcome" and host.preferences_unchanged())
    leave_form()
    return nil
end

local function returning()
    assert(host.screen() == "notice" and host.first_time() == "first-time")
    leave_form()
    return nil
end

local function retry()
    assert(host.screen() == "login" and host.preferences_unchanged())
    host.draw()
    host.remove_opaque_profile()
    host.click("msgbox_yes", 100)
    host.update(101)
    assert(host.screen() == "welcome" and host.preferences_unchanged())
    leave_form()
    return nil
end

local function form_input()
    assert(host.screen() == "welcome" and not host.failed())
    host.shortcut(false, 100)
    assert(not host.closed() and not host.failed())

    assert(host.idle_input(100), "Legacy delivery no longer requests a frame")
    assert(host.click("notice", 101))
    assert(host.screen() == "notice")
    assert(not host.click("leave", 102), "Ignored input requested a frame")
    assert(host.screen() == "notice" and not host.failed())
    host.shortcut(true, 103)
    assert(not host.closed() and not host.failed())
    host.shortcut(false, 104)
    assert(host.closed() and not host.failed())
    return nil
end

local function platform_close()
    assert(host.screen() == "welcome" and not host.failed())
    host.close_window(100)
    assert(host.closed() and host.failed())
    return nil
end

local function form_update()
    assert(host.screen() == "welcome")
    host.update(100)
    host.update(101)
    assert(not host.failed())

    host.click("unavailable", 102)
    host.update(103)
    assert(host.screen() == "welcome" and not host.failed())
    host.click("msgbox_close", 104)

    host.click("notice", 105)
    assert(host.screen() == "notice")
    host.update(106)
    host.update(107)
    assert(not host.failed())

    host.click("leave", 108)
    host.update(109)
    assert(host.screen() == "login" and not host.failed())
    return nil
end

local function form_redraw()
    assert(host.screen() == "welcome" and not host.timeout_redraw() and not host.failed())

    assert(host.input_redraw(), "Input redraw policy did not see the idle welcome screen")
    assert(not host.idle_input(99), "Idle event requested a frame")
    assert(host.click("unavailable", 100))
    assert(host.screen() == "welcome" and host.timeout_redraw())
    host.update(10000)
    assert(not host.timeout_redraw() and not host.failed())
    host.click("msgbox_close", 10001)

    host.click("notice", 10002)
    assert(host.screen() == "notice" and host.timeout_redraw() and not host.input_redraw() and not host.failed())
    return nil
end

local function screen_default()
    assert(host.screen() == "onboarding.connect" and host.preferences_unchanged())
    host.update(10)
    assert(host.screen() == "onboarding.connect" and not host.loading_control("sequence_update_marker"))
    host.update(11)
    assert(host.screen() == "public-server.about" and not host.failed())
    return nil
end

local function screen_reverse()
    host.update(11)
    assert(host.screen() == "onboarding.connect" and host.loading_control("sequence_update_marker"))
    host.update(12)
    assert(host.screen() == "public-server.about" and not host.failed())
    host.update(13)
    assert(host.screen() == "public-server.about" and not host.failed())
    return nil
end

local function screen_rejected()
    host.update(11)
    assert(host.screen() == "onboarding.connect" and host.failed() and host.preferences_unchanged())
    assert(not host.loading_control("sequence_update_marker"), "A rejected plan advanced its screen")
    host.update(12)
    assert(host.screen() == "public-server.about", "Native recovery did not handle completion")
    return nil
end

local function adapter_selected()
    assert(host.screen() == "alternate.connect" and host.first_time() == "first-time" and not host.failed())
    host.update(10)
    assert(host.screen() == "alternate.connect")
    host.update(11)
    assert(host.screen() == "login" and host.first_time() == "returning" and not host.failed())
    return nil
end

local function adapter_retry()
    assert(host.screen() == "login" and host.failed() and host.preferences_unchanged())
    assert(host.first_time() == "absent")
    host.add_opaque_profile()
    host.click("msgbox_yes", 100)
    host.update(101)
    assert(host.screen() == "login" and host.first_time() == "returning", "Retry did not recheck the roster")
    return nil
end

local function new_user_selected()
    assert(host.screen() == "login" and host.first_time() == "returning")
    host.click("newgame", 100)
    assert(host.screen() == "alternate.connect" and host.first_time() == "first-time" and not host.failed())
    host.update(111)
    assert(host.screen() == "login" and host.first_time() == "returning" and not host.failed())
    return nil
end

local function new_user_unavailable()
    assert(host.screen() == "login" and host.set_login_name("Active Agent"))
    host.click("newgame", 100)
    assert(host.screen() == "login" and host.login_name() == "Active Agent" and host.failed())
    assert(host.first_time() == "returning" and host.preferences_unchanged())
    return nil
end

local function new_user_reload()
    assert(host.screen() == "login")
    host.reload(99)
    return new_user_selected()
end

return {
    new_user_reload = new_user_reload,
    new_user_selected = new_user_selected, new_user_unavailable = new_user_unavailable,
    adapter_selected = adapter_selected, adapter_invalid = adapter_retry, adapter_unavailable = adapter_retry,
    screen_default = screen_default, screen_reverse = screen_reverse,
    screen_unavailable = screen_rejected, screen_duplicate = screen_rejected,
    empty = empty, returning = returning, retry = retry, form_input = form_input,
    platform_close = platform_close, form_update = form_update, form_redraw = form_redraw,
}
