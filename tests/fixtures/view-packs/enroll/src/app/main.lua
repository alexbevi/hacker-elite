-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "bank.registration" or operation == "stock-market.registration" or
       operation == "bank.registration-confirmation" or operation == "stock-market.registration-confirmation" then
        return "enroll:enroll"
    end
    return ""
end

local function handle(operation, kind, key, x, y, repeated, ...)
    assert(select("#", ...) == 0)
    if operation == "bank.registration" then
        assert(kind == "action", "Editor keys reached the game entry")
        if key == "join" then return "join" end
    elseif kind == "key" and key == "F9" and not repeated then
        return "finish"
    end
    return ""
end

return { open = open, handle = handle, compose = function() return "other" end }
