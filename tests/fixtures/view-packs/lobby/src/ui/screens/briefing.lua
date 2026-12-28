-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.region("leave", 40, 40, 160, 40, "leave", "")
    return "form"
end

local function handle(state, action)
    if action ~= "leave" then return "" end
    host.command("open", "login")
    return state
end

return {open = function() return "briefing" end, compose = compose, handle = handle}
