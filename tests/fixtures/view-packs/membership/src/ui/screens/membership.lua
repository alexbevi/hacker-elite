-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.text("preview_cancel", "hacker-elite:public-server.membership.cancel", "button",
              270, 380, 100, 20, "cancel", "")
    host.text("review_benefits", "hacker-elite:public-server.membership.continue", "button",
              380, 380, 100, 20, "review", "")
    return "form"
end

local function handle(page, action, running, onboarding)
    if action == "return" then
        host.command("activate", onboarding and "preview_cancel" or "worldmap_connect")
    elseif action == "review" then
        host.command("open", "public-server.benefits")
    elseif action == "cancel" then
        host.command("open", "public-server.menu")
    end
    return page
end

return { open = function() return "preview" end, compose = compose, handle = handle }
