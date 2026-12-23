-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, address)
    host.text("finish", "hacker-elite:desktop.gateway.ok", "button", 300, 350, 50, 20, "finish", "")
    return "form"
end

local function handle(page, action)
    if action == "finish" then host.command("open", "gateway.links") end
    return page
end

return { open = function() return "orientation" end, compose = compose, handle = handle }
