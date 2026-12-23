-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "logs.read" then return "logbook:logbook" end
    if operation == "bank.statement.read" then return "hacker-elite:remote-logs" end
    return ""
end

local function handle(operation, kind, key, x, y, repeated)
    if kind == "key" and key == "F9" and not repeated then
        if operation == "logs.read" then return "scroll" end
        return "close"
    end
    if kind == "action" then
        if key == "move" then return "scroll" end
        if key == "inspect" or key == "pick" then return key end
    end
    return ""
end

local function compose(operation, role)
    assert(role == "list")
    return "other"
end

return { open = open, handle = handle, compose = compose }
