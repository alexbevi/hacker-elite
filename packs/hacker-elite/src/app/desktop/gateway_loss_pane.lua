-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(snapshot, connection)
    if snapshot == "gateway-hardware" or (snapshot == "connection-systems" and connection == "disconnected") then
        return "close"
    end
    return "keep"
end

local function empty()
    return ""
end

return {open = empty, compose = empty, handle = handle}
