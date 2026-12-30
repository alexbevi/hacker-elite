-- SPDX-License-Identifier: GPL-3.0-or-later

local notices = (...).gateway_exchange_notices
local catalog = "hacker-elite:gateway.exchange."
local label_key = {
    cpu = catalog .. "removed.cpu",
    memory = catalog .. "removed.memory",
    security = "",
}

local function compose(count)
    local labels = {}
    for index = 1, count do
        local label = host.item_label(index, label_key[host.item_kind(index)])
        if label ~= "" or #labels > 0 then
            labels[#labels + 1] = label
        end
    end
    return table.concat(labels, "\n")
end

local function compose_notice(count)
    local items = compose(count)
    if items ~= "" then
        local sender, subject, body = notices.recipe("removed")
        host.removal_notice(sender, subject, body, items)
    end
    return nil
end

return { compose = compose, compose_notice = compose_notice }
