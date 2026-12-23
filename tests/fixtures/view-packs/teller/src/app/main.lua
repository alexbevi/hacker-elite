-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "bank.customer-menu" then return "teller:teller" end
    return ""
end

local function handle(operation, kind, key, x, y, repeated)
    if kind == "action" and key == "invalid" then return key end
    if kind == "key" and key == "Space" and not repeated then return "history" end
    return ""
end

return { open = open, handle = handle, compose = function() return "other" end }
