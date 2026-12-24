-- SPDX-License-Identifier: GPL-3.0-or-later
local message = "hacker-elite:onboarding.loading.connecting"

local function compose()
    host.label("headline", "", 40, 80, 420, 32)
    local y = host.measured(message) and 160 or 100
    host.caption("headline", message, 40, y, 600, 32, 100)
    host.wait(100)
    return "overflow"
end

local function handle()
    host.set_label("headline", "hacker-elite:login.proceed.label")
    host.link("unexpected", 40, 200, 200, 4)
    host.finish()
    host.caption("headline", message, 1000, 100, 100, 32, 100)
    return ""
end

return {open = function() return "start" end, compose = compose, handle = handle}
