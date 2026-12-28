-- SPDX-License-Identifier: GPL-3.0-or-later
local views = {
    login = "hacker-elite:login",
    welcome = "startup-form:welcome",
    notice = "startup-form:welcome",
    broken = "startup-form:broken",
}

local function open(operation)
    return views[operation] or ""
end

local function handle(operation, kind, key)
    if operation == "startup" then
        if kind == "roster" then return key == "empty" and "welcome" or "broken" end
        if kind == "saved" then return "notice" end
        if kind == "published" and key == "login" then return "returning" end
        if kind == "published-form" then
            if key == "welcome" then return "keep" end
            if key == "notice" then return "first-time" end
            if key == "broken" then return "first-time" end
        end
    end
    if kind == "action" then return key end
    return ""
end

return {open = open, handle = handle, compose = function() return "none" end}
