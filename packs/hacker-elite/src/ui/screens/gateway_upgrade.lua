-- SPDX-License-Identifier: GPL-3.0-or-later
local notice = (...).gateway_notice
local gateway = "hacker-elite:desktop.gateway."

local function compose(page, address)
    return notice.message(address, {
        title = gateway .. "title",
        subtitle = gateway .. "upgrade.subtitle",
        body = gateway .. "upgrade.body",
    }, gateway .. "continue.tooltip")
end

return notice.new("gateway-upgrade", compose)
