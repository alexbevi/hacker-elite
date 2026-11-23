-- SPDX-License-Identifier: GPL-3.0-or-later
local fixed = {
    {"Government", false},
    {"Protovision", false},
    {"OCP", "OCP remote monitoring system"},
    {"Steve Jackson Games", "Steve Jackson Games Server"},
    {"Introversion Software", "Introversion Software"},
    {"Uplink"}
}
local function prepare()
    local mailboxes, people, player = {}, {}, nil
    for i = 0, host.actor_count() - 1 do
        local kind = host.actor_kind(i)
        if kind == "mailbox" then mailboxes[#mailboxes + 1] = i
        elseif kind == "person" then people[#people + 1] = i
        else player = i end
    end
    if not host.order_known() then
        local added = {}
        for _, definition in ipairs(fixed) do
            for _, i in ipairs(mailboxes) do
                if host.company_name(i) == definition[1] then host.append_actor(i); added[i] = true end
            end
        end
        host.append_actor(player)
        for _, i in ipairs(mailboxes) do if not added[i] then host.append_actor(i) end end
        for _, i in ipairs(people) do host.append_actor(i) end
    end
    for _, i in ipairs(mailboxes) do
        if not host.host_known(i) then
            local company, address = host.company_name(i), nil
            for _, definition in ipairs(fixed) do
                if company == definition[1] then
                    if definition[2] == false then address = host.public_host(i)
                    elseif definition[2] then address = host.computer_address(definition[2])
                    elseif host.roles_known() then address = host.role_address("uplink-internal")
                    else address = "" end
                    break
                end
            end
            if address == nil then address = host.public_host(i) end
            if address ~= "" then host.set_host(i, address) end
        end
        if not host.status_known(i) then host.set_status(i, 0) end
    end
    return nil
end
return {prepare=prepare}
