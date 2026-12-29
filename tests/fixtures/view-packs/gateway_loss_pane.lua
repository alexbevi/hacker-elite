-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(snapshot, connection)
    assert(connection == "disconnected", "Expected the replacement connection")
    if snapshot == "agent-status" then return "close" end
    return "unknown"
end

local function empty()
    return ""
end

return {open = empty, compose = empty, handle = handle}
