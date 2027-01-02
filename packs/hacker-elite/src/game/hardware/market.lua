local function schedule_delivery(warning, install)
    host.queue_hardware_event("hardware-warning", warning)
    host.queue_hardware_event("hardware-install", install)
    return nil
end

local function catalogue()
    for _, item in ipairs({{20, 250}, {60, 1000}, {80, 1300}, {100, 3000},
                           {120, 5000}, {150, 8000}, {200, 12000}}) do
        host.offer("cpu", item[1], item[2])
    end
    for _, item in ipairs({{8, 3000}, {16, 5500}, {24, 8000}, {32, 11000}}) do
        host.offer("memory", item[1], item[2])
    end
    for _, item in ipairs({{1, 1000}, {2, 2000}, {4, 4000}, {6, 6000}, {8, 8000}, {10, 10000}}) do
        host.offer("modem", item[1], item[2])
    end
    host.offer("security", 1, 20000)
    host.offer("security", 2, 10000)
    return nil
end

local function order(category, amount, price, balance, memory, memory_limit, bandwidth, date)
    if balance < price then
        return "credits"
    end
    if (category == "memory" and memory + amount > memory_limit) or
       (category == "modem" and amount > bandwidth) then
        return "capacity"
    end
    if category == "security" then
        if not host.has_security_slot() then
            return "security-slot"
        end
        if not host.has_driver_space() then
            return "driver-space"
        end
    end
    host.charge_hardware_order("hacker-elite:hardware.market.charge")
    schedule_delivery(date + 810 * 60, date + 840 * 60)
    return "ordered"
end

local function deliver(category, amount, cpus, cpu_limit, memory, memory_limit, warning, proximity)
    if warning then
        local next_proximity = proximity == 2147483647 and -2147483648 or proximity + 1
        host.complete("warning", 0, next_proximity)
        return nil
    end
    proximity = proximity == -2147483648 and 2147483647 or math.max(0, proximity - 1)
    if category == "cpu" then
        local slot = cpus + 1
        if cpus >= cpu_limit then
            slot = 1
            local slowest = host.cpu_speed(slot)
            for i = 2, cpus do
                local speed = host.cpu_speed(i)
                if speed < slowest then
                    slowest = speed
                    slot = i
                end
            end
        end
        host.complete("cpu", slot, proximity)
    elseif (category == "memory" and memory + amount > memory_limit) or
           (category == "security" and not host.has_security_slot()) then
        host.complete("refund", 0, proximity)
        host.select_hardware_refund("hardware.delivery-refund")
    elseif category == "security" then
        host.complete("security", 0, proximity)
        host.select_security_driver("hardware.security-driver")
        host.select_driver_placement("hardware.driver-slot", false)
    else
        host.complete(category, 0, proximity)
    end
    return nil
end

return {catalogue = catalogue, order = order, deliver = deliver, schedule_delivery = schedule_delivery}
