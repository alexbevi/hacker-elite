-- SPDX-License-Identifier: GPL-3.0-or-later

local function next_deadline(date, year, month, day, initial)
    if not initial and day < 22 then return date + 7 * 86400 end
    if month == 12 then return host.date(year + 1, 1, 1, 1, 1, 1) end
    return host.date(year, month + 1, 1, 1, 1, 1)
end

local function updated_counters(day, recent, current, previous)
    if day == 1 then
        current, previous = 0, current
    else
        local quarter = previous < 0 and -((-previous) // 4) or previous // 4
        recent = ((recent - quarter + 0x80000000) & 0xffffffff) - 0x80000000
    end
    return math.max(0, recent), current, math.max(0, previous)
end

local function update(day, recent, current, previous)
    host.counters(updated_counters(day, recent, current, previous))
    return nil
end

local function update_hosts(day, count)
    for index = 1, count do
        if host.is_computer(index) then
            local recent = host.recent(index)
            local current = host.current_period(index)
            local previous = host.previous_period(index)
            host.set_counters(index, updated_counters(day, recent, current, previous))
        end
    end
    return nil
end

return {next_deadline = next_deadline, update = update, update_hosts = update_hosts}
