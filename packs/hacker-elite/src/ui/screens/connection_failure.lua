-- SPDX-License-Identifier: GPL-3.0-or-later
local notice, welcome = (...).gateway_notice, (...).welcome
local gateway = "hacker-elite:desktop.gateway."

local function compose(page, address, initial, count, selected, changed, outcome)
    local prefix = gateway .. "connection." .. outcome .. "."
    local message = {
        title = prefix .. "title",
        subtitle = prefix .. "subtitle",
        body = prefix .. "body",
    }
    assert(not host.empty(message.body), "Missing connection failure message")
    welcome.draw(address, message, {
        id = "messagescreen_click 0 " .. address,
        label = gateway .. "ok",
        style = "clipped-button",
        width = 40,
        action = "ok",
    })
    return "form"
end

return notice.new("connection-failure", compose)
