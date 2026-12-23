-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "bank.contacts" then return "addressbook:addressbook" end
    return ""
end

local function handle(operation, kind, key)
    if kind == "key" and key == "Space" then return "save_director" end
    if kind == "action" and key ~= "save_director" then return key end
    return ""
end

return { open = open, handle = handle, compose = function() return "none" end }
