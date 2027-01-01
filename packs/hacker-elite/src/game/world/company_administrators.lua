-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native selection and standalone preparation: docs/evidence/password-administration.md.
local function preorder(count, compare)
    local sorted, stack, root = {}, {}
    for i = 0, count - 1 do sorted[#sorted + 1] = i end
    table.sort(sorted, function(a, b)
        local order = compare(a, b)
        return order < 0 or (order == 0 and a > b)
    end)
    -- Creation indices reconstruct the insertion tree without quadratic host comparisons.
    for _, i in ipairs(sorted) do
        local node, left = {index=i}
        while #stack > 0 and stack[#stack].index > i do left = table.remove(stack) end
        node.left = left
        if #stack > 0 then stack[#stack].right = node else root = node end
        stack[#stack + 1] = node
    end
    local result = {}
    local function visit(node)
        if not node then return end
        result[#result + 1] = node.index
        visit(node.left); visit(node.right)
    end
    visit(root)
    return result
end
local count, eligible
local function person()
    local current = host.person_count()
    if current ~= count then
        count, eligible = current, {}
        for _, i in ipairs(preorder(current, host.person_compare)) do
            if host.person_targetable(i) then
                if not host.person_status_known(i) then error("Administrator status is uncaptured") end
                if host.person_status(i) == 0 then eligible[#eligible + 1] = i end
            end
        end
    end
    if #eligible == 0 then return host.create_person_with("world.person-factory") end
    local slot = (host.random(0, 0x7fffffff) * #eligible) >> 31
    return eligible[slot + 1]
end
return {initialize=function()
    local companies = preorder(host.company_count(), host.company_compare)
    for _, i in ipairs(companies) do
        if not host.administrator_known(i) then
            local name = host.company_name(i)
            if name == "Government" or name == "Uplink" or name == "Player" then
                if not host.managing_director_known(i) then host.capture_managing_director(i, "Unlisted") end
                host.capture_administrator(i, "Unlisted")
            else
                if not host.managing_director_known(i) then
                    host.capture_managing_director(i, host.person_name(person()))
                end
                host.capture_administrator(i, host.person_name(person()))
            end
        end
    end
    return nil
end,
replace=function(name, status)
    if status == 0 then return nil end
    local companies = preorder(host.company_count(), host.company_compare)
    for at = #companies, 1, -1 do
        local i = companies[at]
        if host.administrator_name(i) == name then
            host.set_administrator(i, host.person_name(person()))
        end
    end
    return nil
end,
repair=function()
    local companies = preorder(host.company_count(), host.company_compare)
    for at = #companies, 1, -1 do
        local i = companies[at]
        local owner = host.person_named(host.administrator_name(i))
        if owner >= 0 then
            if not host.person_status_known(owner) then error("Administrator status is uncaptured") end
            if host.person_status(owner) ~= 0 then
                host.set_administrator(i, host.person_name(person()))
            end
        end
    end
    return nil
end}
