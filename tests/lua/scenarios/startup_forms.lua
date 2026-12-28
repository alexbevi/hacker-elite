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

return {empty = empty, returning = returning, retry = retry}
