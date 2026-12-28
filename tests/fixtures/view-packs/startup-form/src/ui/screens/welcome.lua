-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.underlay(0, 0, 1024, 768, 27, 53, 79)
    host.region("leave", 40, 40, 160, 40, "leave", "")
    host.region("notice", 40, 100, 160, 40, "notice", "")
    host.region("unavailable", 40, 160, 160, 40, "broken", "")
    host.region("join", 40, 220, 160, 40, "public-server.registration", "")
    host.region("broken_public_page", 40, 280, 160, 40, "public-server.broken", "")
    host.region("public_server", 40, 340, 160, 40, "public-server.about", "")
    return "form"
end

local function handle(state, action)
    if action == "leave" then
        host.command("open", "login")
    elseif action == "notice" or action == "broken" or action == "public-server.about" or
        action == "public-server.registration" or action == "public-server.broken" then
        host.command("open", action)
    else
        return ""
    end
    return state
end

return {open = function() return "ready" end, compose = compose, handle = handle}
