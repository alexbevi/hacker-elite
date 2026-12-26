-- SPDX-License-Identifier: GPL-3.0-or-later
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local truncate, compare = host.ext_truncate, host.ext_compare
local function normal(mean, variation)
    local sum, last = 0.0
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), number(0x1p-31)), number(sum))
        sum = host.ext_store_float(last)
    end
    mean, variation = integer(mean), integer(variation)
    local value = add(mul(div(variation, integer(3)), sub(last, integer(6))), mean)
    local low, high = sub(mean, variation), add(mean, variation)
    if compare(value, low) < 0 then value = low end
    if compare(value, high) > 0 then value = high end
    return value
end
local function bounded_index(count)
    return (host.random(0, 0x7fffffff) * count) >> 31
end
local function choose_agent()
    local count, root = host.person_count(), nil
    if count == 0 then error("Investigator selection requires captured people") end
    local ordered, rank = {}, {}
    for i = 0, count - 1 do ordered[i + 1] = i end
    table.sort(ordered, function(a, b)
        local order = host.person_compare(a, b)
        return order < 0 or (order == 0 and a > b)
    end)
    for position, i in ipairs(ordered) do rank[i] = position end
    for i = 0, count - 1 do
        local node = {index=i}
        if not root then root = node
        else
            local at = root
            while true do
                local side = rank[i] <= rank[at.index] and "left" or "right"
                if not at[side] then at[side] = node; break end
                at = at[side]
            end
        end
    end
    local eligible = {}
    local function visit(node)
        if not node then return end
        local i = node.index
        if host.person_targetable(i) and host.person_rating(i) > 0 then
            if not host.person_status_known(i) then error("Investigator status is uncaptured") end
            if host.person_status(i) == 0 then eligible[#eligible + 1] = i end
        end
        visit(node.left); visit(node.right)
    end
    visit(root)
    if #eligible == 0 then return -1 end
    return eligible[bounded_index(#eligible) + 1]
end
local function choose_mission(now, notified, investigator, rating)
    local eligible = {}
    for i = 0, host.offer_count() - 1 do
        local kind = host.offer_type(i)
        if host.offer_minimum(i) <= rating and kind ~= 0 and
            (kind ~= 6 or host.offer_hacker(i) ~= investigator) then
            if host.offer_priority(i) then
                host.assign(i)
                host.attempt(notified + (bounded_index(2) + 1) * 3600)
                return nil
            end
            if host.offer_date(i) + 7 * 86400 < now then
                local difficulty = host.offer_difficulty(i)
                local at = #eligible + 1
                for j, previous in ipairs(eligible) do
                    if difficulty < previous.difficulty then at = j; break end
                end
                table.insert(eligible, at, {index=i, difficulty=difficulty})
            end
        end
    end
    if #eligible > 0 then
        local at = math.max(0, truncate(normal(#eligible >> 2, #eligible >> 1)))
        host.assign(eligible[at + 1].index)
        host.attempt(notified + (bounded_index(4) + 1) * 3600)
    end
    return nil
end
local function pursuit_delay()
    host.wait_for(truncate(number(host.ext_store_float(normal(10, 5)))) * 1000)
end

local function advance_pursuit(phase, elapsed, delay, sensitive, at_player, has_next)
    if phase == "dormant" then
        if not sensitive then return "none" end
        pursuit_delay()
        return "alert"
    elseif phase == "alert" then
        if elapsed < delay then return "none" end
        pursuit_delay()
        return "follow"
    elseif phase == "following" then
        if at_player then return "meet" end
        if elapsed < delay then return "none" end
        pursuit_delay()
        return has_next and "advance" or "restart"
    elseif phase == "caught" then
        return "catch"
    end
    error("Unknown LAN pursuit phase")
end

return {initialize=function(count)
        host.set_player_status(0)
        for i = 0, count - 1 do host.set_person_status(i, 0) end
        return nil
    end,
    choose_agent=choose_agent, choose_mission=choose_mission,
    next_deadline=function(date, initial) return initial and date or date + 480 * 60 end,
    advance=advance_pursuit,
    investigation_date=function(date) return date + truncate(normal(30, 10)) end}
