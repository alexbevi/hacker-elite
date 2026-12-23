-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.label("ready", "hacker-elite:boot.ok", 30, 40, 60, 20)
    host.progress("meter", "hacker-elite:boot.download-tooltip", 50, 80, 100, 10, 50)
    host.wait(50)
    return "check"
end

local function handle()
    local width = host.width("meter")
    host.clear_panel()
    host.finish()
    if width < 100 then
        host.play("done.wav", 25)
        host.label("onboarding_return", "hacker-elite:boot.ok", 10, 10, 60, 20)
    end
    return ""
end

return {open = function() return "start" end, compose = compose, handle = handle}
