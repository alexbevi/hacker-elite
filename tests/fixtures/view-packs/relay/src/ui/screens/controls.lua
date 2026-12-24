-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    local y = operation == "gateway.startup" and 60 or 30
    host.button("hacker-elite:login.new-user.label", "hacker-elite:onboarding.return.tooltip", 60, y, 140, 24)
    return "leave"
end

local function compose(stage)
    local x = stage == "completion" and 60 or 240
    host.button("hacker-elite:login.proceed.label", "hacker-elite:onboarding.return.tooltip", x, 120, 140, 24)
    return "resume"
end

local function handle(stage, kind, key, x, y, repeated)
    if kind == "action" and key == "leave" then return "return" end
    if kind == "action" and key == "resume" then return "retry" end
    if kind == "key" and key == "Escape" then return "return" end
    if kind == "key" and key == "Space" and not repeated then return "retry" end
    return ""
end

return { open = open, compose = compose, handle = handle }
