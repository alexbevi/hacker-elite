-- SPDX-License-Identifier: GPL-3.0-or-later

local orders = {
    expanded = "local-pane launcher dialler",
    compact = "dialler",
}

local function order(mode)
    return assert(orders[mode])
end

return {order = order}
