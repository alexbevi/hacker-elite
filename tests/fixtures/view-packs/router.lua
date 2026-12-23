-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "news.read" then host.collection("news") end
    return "reload:alternate"
end

local function handle(operation, kind, key)
    if operation == "news.read" then
        if kind == "key" and key == "Escape" then return "return" end
        return ""
    end
    if kind == "key" and key == "Escape" then return "read" end
    if kind == "key" and key == "Return" then return "escape" end
    return ""
end

local function compose(operation, role)
    if operation == "news.read" then
        assert(role == "list")
        return "none"
    end
    assert(operation == "help.read" and (role == "root" or role == "document"))
    return "other"
end

return { open = open, handle = handle, compose = compose }
