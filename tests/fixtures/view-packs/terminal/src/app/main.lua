-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "console.open" then return "terminal:terminal" end
    return ""
end

local function handle(operation, kind, role)
    assert(operation == "console.open" and kind == "action")
    if role == "submit" then return "edit" end
    if role == "edit" then return "submit" end
    return ""
end

local function compose(operation, role)
    assert(operation == "console.open" and role == "form")
    return "other"
end

return {open = open, handle = handle, compose = compose}
