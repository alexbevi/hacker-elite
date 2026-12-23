-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(route)
    assert(route == "internal.menu" or route == "internal.admin")
    host.collection("operations")
    return "shortcuts:shortcuts"
end

local function handle(route, kind, key)
    assert(route == "internal.menu" or route == "internal.admin")
    if route == "internal.admin" and kind == "key" and key == "Escape" then return "exit" end
    if kind == "key" and key == "Space" then
        return route == "internal.admin" and "audit" or "read"
    end
    return ""
end

local function compose(route, role)
    assert((route == "internal.menu" or route == "internal.admin") and role == "form")
    return "main-menu"
end

return {open = open, handle = handle, compose = compose}
