-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "files.list" then return "storage:storage" end
    return ""
end

local actions = {use = "inspect", move = "scroll"}

local function handle(operation, kind, key, x, y, repeated)
    if kind == "action" then return actions[key] or "" end
    if kind == "key" and key == "F9" and not repeated then return "leave" end
    return ""
end

local function compose(operation, role)
    assert(operation == "files.list" and role == "list")
    return "other"
end

return {open = open, handle = handle, compose = compose}
