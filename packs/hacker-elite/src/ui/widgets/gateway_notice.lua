-- SPDX-License-Identifier: GPL-3.0-or-later
local welcome = (...).welcome
local gateway = "hacker-elite:desktop.gateway."

local function message(address, text, tooltip)
    assert(not host.empty(text.body), "Missing gateway message")
    welcome.draw(address, text, {
        id = "messagescreen_click 0 " .. address,
        label = gateway .. "ok",
        tooltip = tooltip,
        style = "clipped-button",
        width = 40,
        action = "ok",
    })
    return "form"
end

local function handle(page, action, running, connected)
    if action == "ok" or (action == "return" and running) then
        host.command("open", connected and "public-server.menu" or "gateway.links")
    end
    return page
end

local function new(page, compose)
    return {
        open = function() return page end,
        compose = compose,
        handle = handle,
    }
end

return { new = new, message = message }
