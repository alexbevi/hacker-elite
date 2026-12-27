-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(kind, connection)
    assert(connection == "disconnected")
    if kind == "compact" then return "hacker-elite:compact-map" end
    assert(kind == "expanded")
    return "hacker-elite:compact-map"
end

local function empty()
    return ""
end

return { open = empty, compose = empty, handle = handle }
