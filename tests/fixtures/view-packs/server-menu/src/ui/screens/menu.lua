-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, first, count, selected, changed, onboarding)
    local id = onboarding and "preview_exit" or "preview_about"
    host.text(id, "hacker-elite:public-server.menu.about", "option", 140, 125, 300, 32, "leave", "")
    return "form"
end

local function handle(page, action, running, onboarding)
    if action == "leave" then host.command("open", onboarding and "login" or "public-server.about") end
    return page
end

return { open = function() return "preview" end, compose = compose, handle = handle }
