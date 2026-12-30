-- SPDX-License-Identifier: GPL-3.0-or-later
local catalog = "hacker-elite:gateway.exchange."

local function order(price, balance, date, pending)
    if price > balance then return 0 end
    if pending then return -1 end
    local deadline = date + (1440 + host.random_minute()) * 60
    host.charge_gateway()
    host.queue_gateway_exchange(deadline)
    host.order_notice(catalog .. "sender", catalog .. "ordered.subject", catalog .. "ordered.body")
    return deadline
end

local function install(cpus, memory, security, max_cpus, max_memory, max_security)
    while cpus > max_cpus do
        local slowest = 1
        local speed = host.cpu_speed(1)
        for index = 2, cpus do
            local next_speed = host.cpu_speed(index)
            if next_speed < speed then
                slowest, speed = index, next_speed
            end
        end
        host.remove_cpu(slowest)
        cpus = cpus - 1
    end
    if memory > max_memory then host.trim_memory() end
    while security > max_security do
        local index = 1
        while index <= security do
            host.remove_security(index)
            security = security - 1
            index = index + 1
        end
    end
    host.prepare_gateway_removal_notice()
    host.complete_gateway_install()
    host.send_gateway_removal_notice()
    return nil
end

local function deliver()
    return true
end

return {order = order, deliver = deliver, install = install}
