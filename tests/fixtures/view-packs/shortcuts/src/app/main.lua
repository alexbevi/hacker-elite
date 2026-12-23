-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(route)
    assert(route == "internal.menu")
    host.collection("operations")
    return "shortcuts:shortcuts"
end

local function handle(route, kind, key)
    assert(route == "internal.menu")
    if kind == "key" and key == "Space" then return "read" end
    return ""
end

local function compose(route, role)
    assert(route == "internal.menu" and role == "form")
    return "main-menu"
end

return {open = open, handle = handle, compose = compose}
