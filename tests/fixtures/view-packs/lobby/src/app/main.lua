-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "loading.controls" then return "hacker-elite:loading-controls" end
    if operation == "gateway.connect" then return "hacker-elite:gateway-connection" end
    if operation == "profile.feedback" then return "hacker-elite:profile-feedback" end
    if operation == "profile.loading" then return "hacker-elite:profile-loading" end
    if operation == "login.options" then return "hacker-elite:options" end
    if operation == "briefing" then return "lobby:briefing" end
    if operation == "blocked-briefing" then
        host.collection("slots")
        return "lobby:briefing"
    end
    assert(operation == "login")
    return "hacker-elite:login"
end

local function handle(operation, kind, action, x, y, repeated, extra)
    if operation == "login.options" then
        if kind == "action" then return action end
        if kind == "key" and not repeated and action == "Escape" then return "escape" end
        if kind == "key" and not repeated and action == "Space" then return "return" end
        return ""
    end
    if operation == "briefing" then
        return kind == "action" and action or ""
    end
    if operation == "startup" then
        if kind == "published" then return "returning" end
        return "login"
    end
    assert(operation == "login" and kind == "action")
    assert(x == 0 and y == 0 and not repeated and extra == nil)
    if action == "archive" then return "check" end
    if action == "choose" then return "profile" end
    if action == "preferences" then return "settings" end
    if action == "blocked" then return "" end
    return action
end

return {open = open, handle = handle, compose = function() return "none" end}
