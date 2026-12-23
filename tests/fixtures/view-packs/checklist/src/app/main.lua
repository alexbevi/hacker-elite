-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "criminal.cypher" then return "hacker-elite:remote-cypher" end
    if operation ~= "criminal.challenges" then return "" end
    host.collection("challenges")
    return "checklist:checklist"
end

local function handle(operation, kind, key)
    assert(kind == "action")
    if operation == "criminal.cypher" then
        if key == "target" then return "proceed" end
        return ""
    end
    if key == "next" then return "" end
    if key == "missing" then return "next" end
    return key
end

return {open = open, handle = handle, compose = function() return "none" end}
