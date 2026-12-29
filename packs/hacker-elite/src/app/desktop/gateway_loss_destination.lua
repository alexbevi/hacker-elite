-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(ending_available)
    return ending_available and "connection-lost" or "desktop"
end

local function empty()
    return ""
end

return {open = empty, compose = empty, handle = handle}
