-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "company.public-welcome" then return "reception:reception" end
    return ""
end

local function handle(operation, kind, key)
    if kind == "key" and key == "Space" then return "visit" end
    if kind == "action" and key == "invalid" then return key end
    return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
