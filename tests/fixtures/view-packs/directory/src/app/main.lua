-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "internic.public-menu" then return "directory:directory" end
    return ""
end

local function handle(operation, kind, key)
    if kind == "key" and key == "Space" then return "search" end
    if kind == "action" then return key end
    return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
