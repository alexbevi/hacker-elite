-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "help.read" then return "reload:alternate" end
    return ""
end

local function handle(operation, kind, key)
    assert(operation == "help.read")
    if kind == "key" and key == "Escape" then return "read" end
    if kind == "key" and key == "Return" then return "escape" end
    return ""
end

local function compose(operation, role)
    assert(operation == "help.read" and (role == "root" or role == "document"))
    return "other"
end

return { open = open, handle = handle, compose = compose }
