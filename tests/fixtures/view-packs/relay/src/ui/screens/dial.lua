-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
    host.group_image("relay.key", "A", "dialler/two_h.tif", "dialler/two.tif", 320, 400, 29, 29)
    host.group_field("relay.address", 360, 400, 100, 20)
    host.group_show()
    host.wait(7)
    return "pending"
end

local function handle(phase, address)
    assert(phase == "pending")
    host.group_text("relay.address", address)
    host.group_highlight("relay.key")
    return ""
end

return { open = function() return "start" end, compose = compose, handle = handle }
