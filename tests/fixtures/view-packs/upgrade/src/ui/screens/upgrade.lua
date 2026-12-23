-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address)
    assert(address == "127.0.0.1")
    host.text("hold", "hacker-elite:desktop.gateway.ok", "button", 220, 330, 80, 20, "hold", "")
    return "form"
end

local function handle(page, action, running, connected)
    assert(action == "hold" and not running and connected)
    return page
end

return { open = function() return "preview" end, compose = compose, handle = handle }
