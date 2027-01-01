-- SPDX-License-Identifier: GPL-3.0-or-later
local excluded = {Player=true, Government=true, Uplink=true, ["Sample Company"]=true,
    ARC=true, Arunmor=true, ["Darwin Research Associates"]=true}

local function preorder(count, compare)
    local ordered, rank, root = {}, {}, nil
    for i=0,count-1 do ordered[i+1]=i end
    table.sort(ordered, function(a, b)
        local order = compare(a, b)
        -- Later equal keys belong to the left of the earlier keys.
        return order < 0 or (order == 0 and a > b)
    end)
    for position,i in ipairs(ordered) do rank[i]=position end
    for i=0,count-1 do
        local node={index=i}
        if not root then root=node else
            local at=root
            while true do
                local side=rank[i]<=rank[at.index] and "left" or "right"
                if not at[side] then at[side]=node;break end
                at=at[side]
            end
        end
    end
    local result,stack={},{}
    if root then stack[1]=root end
    while #stack>0 do
        local node=table.remove(stack);result[#result+1]=node.index
        if node.right then stack[#stack+1]=node.right end
        if node.left then stack[#stack+1]=node.left end
    end
    return result
end

local function random_number(bound)
    local draw = host.random(0, 0x7fffffff)
    if bound <= 0 then return bound - 1 end
    return (draw * bound) >> 31
end

local cached_count,eligible=-1,{}
local function random_computer()
    if cached_count~=host.computer_count() then
        eligible={}
        cached_count=host.computer_count()
        local first_by_name = {}
        for _, i in ipairs(preorder(cached_count, host.computer_compare)) do
            local name = host.computer_text(i, "name")
            local target = first_by_name[name] or i
            first_by_name[name] = target
            if (host.computer_type(target) & 14) ~= 0 and host.computer_running(target) and
                host.computer_targetable(target) and host.computer_text(target, "company") ~= "Government" then
                eligible[#eligible + 1] = target
            end
        end
    end
    if #eligible>0 then return eligible[random_number(#eligible)+1] end
    local companies=preorder(host.company_count(),host.company_compare)
    if #companies==0 then error("NPC relay creation requires companies") end
    while true do
        local company=companies[random_number(#companies)+1]
        if not excluded[host.company_name(company)] and host.company_type(company)~=0 then
            return host.internal_services(company)
        end
    end
end

local function cleanup(skill, source)
    local owner=host.investigator()
    local locations
    for slot=0,host.count()-1 do
        if host.matches(slot,source) then
            local date=host.date(slot)
            if skill==2 or skill==3 then
                host.replace(slot,date,"Unknown",owner,-1,0)
            elseif skill>=4 then
                host.clear(slot)
                local copied=false
                for other=0,host.count()-1 do
                    if host.different_source(other,source) then
                        host.copy(slot,other,date,0);copied=true;break
                    end
                end
                if not copied then
                    locations=locations or preorder(host.location_count(),host.location_compare)
                    local address=host.location(locations[random_number(#locations)+1])
                    host.replace(slot,date,address," ",1,0)
                    host.set_data(slot,0,host.file_access_text())
                end
            end
        end
    end
end

return {establish=function(skill,target)
    host.reset()
    local bound = skill // 3
    if skill < 0 then bound = -((-skill) // 3) end
    local draw = random_number(bound)
    local used={[host.route_address(0)]=true}
    for _=1,draw+2 do
        local address
        repeat address=host.computer_text(random_computer(),"address") until not used[address] and address~=target
        host.hop(address);used[address]=true
    end
    host.hop(target)
    host.connect(host.trace_action() > 0)
    local at = random_number(draw + 1)
    local source = math.max(0, at)
    -- Negative indices start at the route head. The second lookup advances the cached
    -- position unless the first index was -1, the list's uncached sentinel.
    local bank = at == -1 and 0 or source + 1
    host.bank(bank)
    cleanup(skill, host.route_address(source))
    host.disconnect()
    host.reset()
    return nil
end}
