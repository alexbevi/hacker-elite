-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, first, count, selected, changed, onboarding, defcon)
    assert(onboarding and defcon and address == "")
    local x = host.coordinate(3, "x")
    local y = host.coordinate(3, "y")
    host.text("preview_city", "hacker-elite:gateway.city.new-york", "button", x, y, 130, 22, "near", "")
    host.text("bad_choice", "hacker-elite:gateway.city.london", "button", 450, 450, 130, 22, "outside", "")
    return "form"
end

local function handle(page, action)
    if action == "near" then host.command("choose", "3") end
    if action == "outside" then host.command("choose", "8") end
    return page
end

return { open = function() return "local" end, compose = compose, handle = handle }
