-- SPDX-License-Identifier: GPL-3.0-or-later
local function standalone()
    assert(host.screen() == "login")
    host.click("newgame", 100)
    assert(host.screen() == "onboarding.connect")
    host.remember("onboarding_return")

    host.click("onboarding_return", 101)
    assert(host.failed() and host.screen() == "onboarding.connect" and host.retained())
    host.click("msgbox_close", 102)
    host.finish_loading(100)
    assert(host.screen() == "notice" and not host.retained() and not host.session())
    assert(host.pixel(0, 0) == 0x1b354f)

    host.click("leave", 7200)
    assert(host.screen() == "login" and not host.session())
    return nil
end

return {standalone = standalone}
