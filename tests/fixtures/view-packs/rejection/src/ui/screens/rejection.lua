-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address, initial, count, selected, changed, outcome)
    assert(address == "127.0.0.1" and outcome == "offline")
    host.text("stay", "hacker-elite:desktop.gateway.ok", "button", 220, 330, 80, 20, "stay", "")
    return "form"
end

local function handle(page, action)
    assert(action == "stay" or action == "return")
    return page
end

return { open = function() return "preview" end, compose = compose, handle = handle }
