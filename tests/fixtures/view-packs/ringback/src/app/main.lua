-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "phone.call" then return "ringback:ringback" end
    return ""
end

return {open = open, handle = function() return "" end, compose = function() return "none" end}
