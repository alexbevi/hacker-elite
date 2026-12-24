-- SPDX-License-Identifier: GPL-3.0-or-later
local retry_tips = {
    completion = "hacker-elite:gateway.completion.retry-tooltip",
    startup = "hacker-elite:session.open.retry-tooltip",
}

local function open()
    host.button("hacker-elite:onboarding.return.label", "hacker-elite:onboarding.return.tooltip",
                864, 10, 150, 20)
    return "back"
end

local function compose(stage)
    host.button("hacker-elite:gateway.completion.retry", assert(retry_tips[stage]), 270, 380, 100, 20)
    return "again"
end

local function handle(stage, kind, key)
    if kind == "action" and key == "back" then return "return" end
    if not retry_tips[stage] then return "" end
    if kind == "action" and key == "again" then return "retry" end
    if kind == "key" and (key == "Return" or key == "Keypad Enter") then return "retry" end
    return ""
end

return { open = open, compose = compose, handle = handle }
