-- SPDX-License-Identifier: GPL-3.0-or-later
local dialler = (...).dialler

local function compose(cursor)
    dialler.cache()
    dialler.prepare(100, 100)
    host.group_show()
    host.wait(dialler.interval)
    return cursor
end

local function handle(cursor, address)
    return dialler.advance(address, tonumber(cursor)) or ""
end

return { open = function() return "1" end, compose = compose, handle = handle }
