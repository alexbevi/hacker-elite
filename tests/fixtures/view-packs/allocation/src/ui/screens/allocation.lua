-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, first, count, selected, changed, onboarding)
    assert(onboarding and address == "")
    host.text("continue", "hacker-elite:gateway.explanation.done", "button", 30, 40, 110, 20, "dial", "")
    host.text("change", "hacker-elite:gateway.city.london", "button", 30, 80, 110, 20, "change", "")
    return "form"
end

local function handle(page, action)
    if action == "dial" then host.command("open", "gateway.connect") end
    if action == "change" then host.command("choose", "0") end
    return page
end

return { open = function() return "allocation" end, compose = compose, handle = handle }
