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

    host.remember("public_server")
    host.click("join", 7200)
    assert(host.screen() == "notice" and host.retained())
    host.click("msgbox_close", 7201)
    host.click("broken_public_page", 7202)
    assert(host.screen() == "notice" and host.retained())
    host.click("msgbox_close", 7203)

    host.click("public_server", 7204)
    assert(host.screen() == "public-server.about" and not host.retained() and not host.session())
    host.click("publicserver_ok", 7205)
    assert(host.screen() == "public-server.menu")
    host.update(8205)
    host.click("publicserver_option1", 8206)
    assert(host.screen() == "public-server.membership")
    host.click("publicserver_continue", 8207)
    assert(host.screen() == "public-server.registration" and not host.session())
    host.click("onboarding_return", 8208)
    assert(host.screen() == "login" and not host.session())
    return nil
end

return {standalone = standalone}
