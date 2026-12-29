-- SPDX-License-Identifier: GPL-3.0-or-later

local orders = {
    navigation = "gateway-layout launcher dialler",
    ["launcher-requests"] = "launcher dialler",
    gateway = "gateway-layout launcher",
    tasks = "task-windows",
}

local function order(phase)
    return assert(orders[phase])
end

return {order = order}
