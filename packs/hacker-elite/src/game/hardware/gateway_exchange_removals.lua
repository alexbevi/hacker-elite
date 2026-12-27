-- SPDX-License-Identifier: GPL-3.0-or-later

local label_key = {
    cpu = "hacker-elite:gateway.exchange.removed.cpu",
    memory = "hacker-elite:gateway.exchange.removed.memory",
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

return { compose = compose }
