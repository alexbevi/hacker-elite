-- SPDX-License-Identifier: GPL-3.0-or-later
local function deny()
    host.deny()
end

return {
    connection = function() error("connection failed") end,
    authenticate = deny,
    credential = deny,
    password = deny,
    cypher = deny,
    permits = function() return false end,
}
