-- SPDX-License-Identifier: GPL-3.0-or-later
local function allocate(event, count)
    for i = 1, count do
        local priority = host.priority(i)
        if event == "add" then priority = i == count and 1.0 or 0.0 end
        host.publish_priority(i, priority)
    end
    return nil
end
local function work(budget)
    host.publish_work(0.0, budget * 2, 0.0)
    return nil
end
local function cycle(cpu_speed, elapsed, game_speed)
    local due = game_speed > 0 and elapsed >= 5
    host.publish_cycle(due, due and cpu_speed // 5 or 0)
    return nil
end
return {allocate=allocate, work=work, cycle=cycle}
