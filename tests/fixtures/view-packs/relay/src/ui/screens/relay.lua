-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(phase, now)
    host.link("beam", 40, 40, 50, 4)
    host.wait(now)
    return "ready"
end

local function handle(phase)
    assert(phase == "ready")
    host.remove("beam")
    host.finish()
    return ""
end

return { open = function() return "start" end, compose = compose, handle = handle }
