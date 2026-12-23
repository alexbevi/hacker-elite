-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(route)
    assert(route == "internal.security")
    host.collection("devices")
    host.parent("main")
    return "switches:switches"
end

local function handle(route, kind, key)
    assert(route == "internal.security")
    if kind == "key" and key == "Space" then return "return" end
    if kind == "action" then return key end
    return ""
end

local function compose(route, role)
    assert(route == "internal.security" and role == "form")
    return "main-menu"
end

return {open = open, handle = handle, compose = compose}
