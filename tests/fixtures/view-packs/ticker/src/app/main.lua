-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "stock-market.quotes" then return "ticker:ticker" end
    return ""
end

local function handle(operation, kind, key, x, y, repeated)
    if kind == "key" and key == "F9" and not repeated then return "order" end
    return ""
end

return { open = open, handle = handle, compose = function() return "other" end }
