-- SPDX-License-Identifier: GPL-3.0-or-later
local function modified(slot)
    for _, field in ipairs({"type", "suspicious", "source", "owner", "date"}) do
        if not host.equal_original(slot, field) then return true end
    end
    return false
end
local function step(destination, date, skill, computer_type, company_type)
    local slot = host.next_visible(-1)
    while slot ~= -1 do
        local kind = host.integer(slot, "type")
        if kind == -1 then
            if skill > 6 then host.restore(slot, "marker") end
        elseif skill > 8 and modified(slot) then host.restore(slot, "modified") end
        kind = host.integer(slot, "type")
        local recorded = host.integer(slot, "date")
        if recorded > date - 10 and recorded < date + 10 and
            (kind == 4 or kind == 5) and host.matches(slot, "data1", destination) then
            if kind == 4 then host.publish("origin", slot); return nil end
            if not host.has_source(slot) then host.reject(slot, "source-unavailable")
            elseif computer_type == 8 and skill <= 5 then host.reject(slot, "computer-skill")
            elseif company_type == 6 and skill <= 7 then host.reject(slot, "company-skill")
            else host.publish("follow", slot); return nil end
        end
        slot = host.next_visible(slot)
    end
    host.publish(computer_type == 16 and "gateway" or "missing", -1)
    return nil
end
return {step=step}
