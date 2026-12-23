-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.link("beam", 40, 40, 50, 4)
    host.wait(7)
    return "ready"
end

local function handle()
    host.remove("beam")
    host.play("done.wav", 25)
    host.finish()
    host.wait(7)
    return "again"
end

return { open = function() return "start" end, compose = compose, handle = handle }
