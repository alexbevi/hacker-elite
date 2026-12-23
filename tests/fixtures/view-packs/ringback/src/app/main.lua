-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(operation)
    if operation == "gateway.restore" then return "hacker-elite:gateway-login" end
    if operation == "gateway.disconnected" then return "hacker-elite:disconnected" end
    if operation == "gateway.links" then
        host.collection("links")
        return "hacker-elite:links"
    end
    if operation == "phone.call" then return "ringback:ringback" end
    return ""
end

return {open = open, handle = function(_, kind, key) return kind == "action" and key or "" end, compose = function() return "none" end}
