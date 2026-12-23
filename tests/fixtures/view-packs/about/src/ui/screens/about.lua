-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, first, count, selected, changed, onboarding)
    local id = onboarding and "onboarding_preview" or "desktop_preview"
    host.text(id, "hacker-elite:public-server.about.ok", "button", 300, 370, 40, 20, "leave", "")
    return "form"
end

local function handle(page, action)
    if action == "leave" then host.command("open", "login") end
    return page
end

return { open = function() return "preview" end, compose = compose, handle = handle }
