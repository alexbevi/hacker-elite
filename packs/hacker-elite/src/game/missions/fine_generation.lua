-- SPDX-License-Identifier: GPL-3.0-or-later
local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

return {generate=function(amount, due, payer)
    local count, root = host.computer_count()
    if count == 0 then error("No captured computers") end
    local indices, ranks = {}, {}
    for i = 1, count do indices[i] = i end
    table.sort(indices, function(a, b) return host.computer_compare(a, b) < 0 end)
    for rank, i in ipairs(indices) do ranks[i] = rank end
    for i = 1, count do
        local node = {index=i}
        if not root then root = node
        else
            local current = root
            while true do
                local side = ranks[i] < ranks[current.index] and "left" or "right"
                if not current[side] then current[side] = node; break end
                current = current[side]
            end
        end
    end
    local eligible = {}
    local function visit(node)
        if not node then return end
        local i = node.index
        if host.computer_type(i) & 8 ~= 0 and host.computer_running(i) and
            host.computer_targetable(i) and host.computer_owner(i) ~= "Government" then
            eligible[#eligible+1] = i
        end
        visit(node.left); visit(node.right)
    end
    visit(root)
    if #eligible == 0 then error("No eligible fine bank") end
    local bank = eligible[scaled_draw(#eligible) + 1]
    local accounts = host.account_count(bank)
    if accounts == 0 then error("Fine bank has no accounts") end
    local account = scaled_draw(accounts) + 1
    if payer == "PLAYER" then payer = host.player_name() end
    scaled_draw(96)
    scaled_draw(60)
    host.fine_due_recipe("hacker-elite:calendar.long", true)
    host.fine(bank, account, amount, due, payer, "internal@" .. host.company_name() .. ".net", 0, -1, 0,
        "hacker-elite:world.company.name", "hacker-elite:missions.fine.description",
        "hacker-elite:missions.fine.details")
    return nil
end}
