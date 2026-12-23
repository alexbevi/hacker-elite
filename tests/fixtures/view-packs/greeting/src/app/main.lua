-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "test.welcome" or operation == "criminal.welcome" then
        return "greeting:greeting"
    end
    return ""
end

local function handle(operation, kind, key)
    if kind == "action" then return key end
    if kind == "key" and key == "Space" then return "escape" end
    return ""
end

local function compose(operation, role)
    assert(role == "form")
    return "other"
end

return { open = open, handle = handle, compose = compose }
