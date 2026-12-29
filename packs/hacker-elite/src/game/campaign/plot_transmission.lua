-- SPDX-License-Identifier: GPL-3.0-or-later
local excluded = {Player=true, Government=true, Uplink=true, ["Sample Company"]=true,
    ARC=true, Arunmor=true, ["Darwin Research Associates"]=true}

local function draw_slot(count)
    return ((host.random(0, 0x7fffffff) * count) >> 31) + 1
end

local function fallback()
    local companies = {}
    local eligible = false
    for position = 1, host.company_count() do
        local company = host.company_index(position)
        companies[position] = not excluded[host.company_name(company)] and host.company_type(company) ~= 0 and company
        eligible = eligible or not not companies[position]
    end
    if not eligible then error("Transmission needs an eligible company") end
    local company
    repeat company = companies[draw_slot(#companies)] until company
    return host.internal_services(company)
end

local function target_for(mask)
    local targets, first_named = {}, {}
    for position = 1, host.computer_count() do
        local computer = host.computer_index(position)
        local name = host.computer_name(computer)
        local target = first_named[name] or computer
        first_named[name] = target
        if (host.computer_type(target) & mask) ~= 0 and host.available(target) and host.computer_company(target) ~= "Government" then
            targets[#targets + 1] = target
        end
    end
    if #targets == 0 then return fallback() end
    return targets[draw_slot(#targets)]
end

local function attempt(target, tracing, reached)
    if not host.clean(target) then return end
    local total, running = host.system_count(target), host.running_systems(target)
    host.attempt(target, not tracing or (not reached and running < total))
end

local function spread_targets(tracing, reached)
    local internal = target_for(2)
    local ordinary = target_for(6)
    attempt(internal, tracing, reached)
    attempt(ordinary, tracing, reached)
    return nil
end

local function spread(trace)
    return spread_targets(trace ~= 0, trace == 2)
end

local function spread_facts(tracing, cursor, last_hop)
    return spread_targets(tracing, tracing and cursor == last_hop)
end

return {spread=spread, spread_facts=spread_facts, choose=target_for}
