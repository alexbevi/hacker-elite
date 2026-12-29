-- SPDX-License-Identifier: GPL-3.0-or-later
local function notice()
    assert(host.screen() == "notice" and host.playing() and not host.failed())
    host.update(200)
    assert(host.wait_timeout(201) == 7 and host.playing() and not host.failed())
    return nil
end

local function welcome()
    assert(host.screen() == "welcome" and not host.playing() and not host.failed())
    assert(host.wait_timeout(97) == 400)
    assert(host.wait_with_effect(98) == 16)
    assert(host.wait_timeout(99) == 400 and not host.failed())
    host.click("unavailable", 100)
    host.update(101)
    assert(host.screen() == "welcome" and host.dialog() and not host.playing() and not host.failed())
    host.click("msgbox_close", 102)
    host.click("notice", 103)
    host.update(104)
    return notice()
end

local function reload()
    local replacement = [[return {request = function(previous, current, previous_operation, operation)
        if current == "loading" then
            assert(previous == "login" and previous_operation == "login")
            return true
        end
        assert(current == "login" and previous == "loading" and operation == "login")
        return false
    end}]]

    assert(host.screen() == "login" and not host.playing() and not host.failed())
    host.edit_request(replacement)
    host.reload(100)
    host.update(101)
    assert(not host.dialog() and not host.playing() and not host.failed())

    host.edit_request("return {}")
    host.reload(102)
    assert(host.dialog() and not host.playing() and not host.failed())
    host.click("msgbox_close", 103)
    host.click("newgame", 104)
    host.update(105)
    assert(host.screen() == "loading" and host.playing() and not host.failed())

    host.click("onboarding_return", 106)
    host.update(107)
    assert(host.screen() == "login" and host.playing() and not host.failed())
    host.edit_request(replacement)
    host.reload(108)
    host.update(109)
    assert(not host.dialog() and host.playing() and not host.failed())
    return nil
end

return {notice = notice, welcome = welcome, reload = reload}
