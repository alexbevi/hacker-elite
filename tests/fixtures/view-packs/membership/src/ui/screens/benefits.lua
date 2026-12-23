-- SPDX-License-Identifier: GPL-3.0-or-later
local destinations = {
    back = "public-server.membership",
    bypass = "public-server.registration",
    missing = "public-server.missing",
}

local function compose()
    host.text("benefits_back", "hacker-elite:public-server.membership.cancel", "button",
              100, 380, 100, 20, "back", "")
    host.text("benefits_bypass", "hacker-elite:public-server.membership.continue", "button",
              210, 380, 100, 20, "bypass", "")
    host.text("benefits_missing", "hacker-elite:public-server.membership.continue", "button",
              320, 380, 100, 20, "missing", "")
    return "form"
end

local function handle(page, action)
    if destinations[action] then host.command("open", destinations[action]) end
    return page
end

return { open = function() return "benefits" end, compose = compose, handle = handle }
