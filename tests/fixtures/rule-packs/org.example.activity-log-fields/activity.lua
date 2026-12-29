-- SPDX-License-Identifier: GPL-3.0-or-later

local caption = "org.example.activity-log-fields:activity.observation"

local function update(computers, locations)
    host.random(0, 999)
    local added = host.add_log(1, locations, caption, "Night Shift", 7, 2)
    if not added then
        assert(host.add_file(1, "log-bank-unavailable", 1))
    end

    if computers == 2 then
        host.add_log(2, 1, caption, string.rep("x", 128), 7, 2)
    elseif computers == 3 then
        host.add_log(2, 1, caption, "Night Shift", 2147483648, 2)
    elseif computers == 4 then
        host.add_log(2, 1, "unrelated:activity.observation", "Night Shift", 7, 2)
    elseif computers == 5 then
        host.add_log(2, locations + 1, caption, "Night Shift", 7, 2)
    end
    return nil
end

return {update = update}
