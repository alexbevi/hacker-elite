-- SPDX-License-Identifier: GPL-3.0-or-later
local notices = (...).gateway_exchange_notices

local function charge_and_queue(deadline)
    host.charge_gateway()
    host.queue_gateway_exchange(deadline)
end

local function order(price, balance, date, pending)
    if price > balance then return 0 end
    if pending then return -1 end
    local deadline = date + (1440 + host.random_minute()) * 60
    charge_and_queue(deadline)
    host.order_notice(notices.recipe("ordered"))
    return deadline
end

local function finish_order(deadline)
    charge_and_queue(deadline)
    host.send_gateway_order_notice()
    return nil
end

local function finish_install(already_completed, prepare, complete, ...)
    if not already_completed then
        prepare()
        complete(...)
    end
    host.send_gateway_removal_notice()
    return nil
end

local function prepare_removal_notice()
    host.prepare_gateway_removal_notice("gateway.exchange-removals")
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
    return finish_install(false, prepare_removal_notice, host.complete_gateway_install_with_proximity, 0)
end

local function legacy_finish_install(already_completed)
    return finish_install(already_completed, host.prepare_gateway_removal_notice, host.complete_gateway_install)
end

local function deliver()
    return true
end

return {
    order = order,
    deliver = deliver,
    install = install,
    finish_order = finish_order,
    finish_install = legacy_finish_install,
}
