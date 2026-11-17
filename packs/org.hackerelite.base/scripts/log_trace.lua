-- SPDX-License-Identifier: GPL-3.0-or-later
local function modified(slot)
    for _, field in ipairs({"type", "suspicious", "source", "owner", "date"}) do
        if not host.equal_original(slot, field) then return true end
    end
    return false
end
local function recover(slot, skill)
    local kind = host.integer(slot, "type")
    if kind == -1 then
        if skill > 6 then host.restore(slot, "marker") end
    elseif skill > 8 and modified(slot) then host.restore(slot, "modified") end
end
local function step(destination, date, skill, computer_type, company_type)
    local slot = host.next_visible(-1)
    while slot ~= -1 do
        recover(slot, skill)
        local kind = host.integer(slot, "type")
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
local function attribute(endpoint, suspect)
    if host.person_host(suspect) == endpoint then return suspect end
    local root
    for i = 0, host.person_count() - 1 do
        local node = {index=i}
        if not root then root = node
        else
            local at = root
            while true do
                local key = host.person_name_compare(i, at.index) <= 0 and "left" or "right"
                if not at[key] then at[key] = node; break end
                at = at[key]
            end
        end
    end
    local function visit(node)
        if not node then return -1 end
        if host.person_host(node.index) == endpoint then return node.index end
        local left = visit(node.left)
        if left ~= -1 then return left end
        return visit(node.right)
    end
    return visit(root)
end
local function attempt(hacker, skill, suspect)
    local attributed = {}
    local slot = host.next_visible(-1)
    while slot ~= -1 do
        recover(slot, skill)
        if host.integer(slot, "suspicious") ~= 0 and host.matches(slot, "owner", hacker) then
            host.clear_suspicion(slot)
            if host.integer(slot, "type") == 2 then
                local endpoint = host.lookup(slot)
                if endpoint ~= "" then
                    local person = attributed[endpoint]
                    if person == nil then person = host.attribute(slot); attributed[endpoint] = person end
                    if person ~= -1 then host.publish("attributed", slot, person); return nil end
                    host.unattributed(slot)
                end
            end
        end
        slot = host.next_visible(slot)
    end
    host.publish("exhausted", -1, -1)
    return nil
end
return {step=step, attempt=attempt, attribute=attribute}
