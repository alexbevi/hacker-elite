-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address)
    assert(address == "127.0.0.1")
    host.text("more", "hacker-elite:desktop.gateway.yes", "button", 220, 330, 80, 20, "next", "")
    return "form"
end

local function handle(page, action)
    if action == "next" then host.command("dialog", "orientation") end
    return page
end

return { open = function() return "preview" end, compose = compose, handle = handle }
