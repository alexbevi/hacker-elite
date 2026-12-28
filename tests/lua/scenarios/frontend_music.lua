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

return {notice = notice, welcome = welcome}
