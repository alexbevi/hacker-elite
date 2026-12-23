-- SPDX-License-Identifier: GPL-3.0-or-later
local notice = (...).gateway_notice

local function compose(page, address, initial, count, selected, changed, outcome)
    local prefix = "hacker-elite:desktop.gateway.connection." .. outcome .. "."
    return notice.message(address, {
        title = prefix .. "title",
        subtitle = prefix .. "subtitle",
        body = prefix .. "body",
    })
end

return notice.new("connection-failure", compose)
