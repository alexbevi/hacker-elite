-- SPDX-License-Identifier: GPL-3.0-or-later
local passwords
local function words()
    if passwords then return passwords end
    local bytes, result, start = host.resource("data/wordlist.txt"), {}, nil
    for i = 1, #bytes + 1 do
        local b = string.byte(bytes, i)
        if b == 0 then error("NUL in password pool is unsupported") end
        if b == nil or b == 32 or (b >= 9 and b <= 13) then
            if start then result[#result + 1] = string.sub(bytes, start, i - 1); start = nil end
        elseif not start then start = i end
    end
    if #result == 0 then error("Empty security password pool") end
    passwords = result
    return result
end
local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function password_word()
    local pool = words()
    local capacity = ((#pool + 99) // 100) * 100
    local slot
    repeat slot = scaled_draw(capacity) + 1 until slot <= #pool
    return pool[slot]
end
local function password()
    if #password_word() > 8 then error("Discarded password exceeds native capacity") end
    local value, buffer = password_word(), {}
    for i = 1, 8 do buffer[i] = string.byte(value, i) or 0 end
    for _ = 1, scaled_draw(5) do
        local index = scaled_draw(8) + 1
        buffer[index] = 97 + scaled_draw(26)
    end
    local result = {}
    for i = 1, 8 do
        if buffer[i] == 0 then break end
        result[#result + 1] = string.char(buffer[i])
    end
    return table.concat(result)
end
local function reset(i)
    local kind, address, role = host.computer_type(i), host.computer_address(i), host.computer_role(i)
    local names
    if kind == 2 or kind == 4 then names = {"admin"}
    elseif kind == 0 and (address == "653.76.235.432" or address == "785.234.87.124" or address == "443.65.765.2"
        or role == "social-security" or role == "academic" or role == "criminal") then names = {"admin", "readwrite", "readonly"} end
    for _, name in ipairs(names or {}) do
        local account = host.account_index(i, name)
        if account < 0 then error("Missing security reset account") end
        host.password(i, account, password())
    end
    host.enable_all(i)
    return names ~= nil
end
local report, acknowledge_deletion, untrack, notify, clear_infection = 1, 2, 4, 8, 16

local function has_disabled_system(i, count)
    for s = 0, count - 1 do
        if not host.system_enabled(i, s) then return true end
    end
    return false
end

local function check(i)
    if not host.computer_running(i) then
        if not host.revelation_known(i) then error("Unknown Revelation history") end
        if not host.files_known(i) then error("Unknown deletion history") end
        if host.revelation_version(i) == 0.0 then
            host.recover_with_effects(i, clear_infection | acknowledge_deletion | report)
        else
            host.recover_with_effects(i, clear_infection | acknowledge_deletion | untrack | notify)
        end
        return nil
    end
    local detected, player_exempt = false, nil
    if host.logs_known(i) then
        for slot = 0, host.log_extent(i) - 1 do
            if host.log_populated(i, slot) then
                local flag = host.log_suspicion(i, slot)
                if flag == 1 then
                    local exempt = false
                    if host.log_owner(i, slot) == "PLAYER" then
                        if player_exempt == nil then
                            player_exempt = false
                            for m = 0, host.player_mission_count() - 1 do
                                if host.player_mission_type(m) == 6 and
                                    host.player_mission_target(m) == host.computer_address(i) then player_exempt = true end
                            end
                        end
                        exempt = player_exempt
                    end
                    if exempt then host.log_set_suspicion(i, slot, 0, "visible")
                    else host.log_set_suspicion(i, slot, 2, "paired"); detected = true end
                elseif flag == 2 then
                    host.hacked(i, slot)
                    host.log_set_suspicion(i, slot, 3, "paired")
                end
            end
        end
    else host.logs_unavailable(i) end
    if host.files_deleted(i) then
        local categories = {"SCIENTIFIC", "CORPORATE", "CUSTOMER", "SOFTWARE"}
        host.deleted(i, categories[scaled_draw(#categories) + 1])
        detected = true
    end
    local disabled = has_disabled_system(i, host.system_count(i))
    if detected or disabled then reset(i) end
    return nil
end

local function unchanged(i)
    if not host.computer_running(i) or not host.logs_known(i) or host.files_deleted(i) then return false end
    local slots, systems = host.log_extent(i), host.system_count(i)
    if 2 * slots + systems > 32 then return false end
    for slot = 0, slots - 1 do
        if host.log_populated(i, slot) and host.log_suspicion(i, slot) ~= 0 then return false end
    end
    return not has_disabled_system(i, systems)
end

local function sweep()
    local count = host.computer_count()
    local root
    for i = 0, count - 1 do
        local node = {index=i}
        if not root then root = node
        else
            local at = root
            while true do
                local key = host.name_compare(i, at.index) <= 0 and "left" or "right"
                if not at[key] then at[key] = node; break end
                at = at[key]
            end
        end
    end
    local function visit(node)
        if not node then return end
        local i = node.index
        -- Even a linear tree fits the parent budget: 1 + 320*319/2 comparisons + 320*(5+32+1) calls.
        if count > 320 or not unchanged(i) then host.check_computer(i) end
        visit(node.left); visit(node.right)
    end
    visit(root)
    return nil
end
local function disconnect(cursor)
    local size = host.route_count()
    for counter = cursor - (size - 1) // 2, 0, -1 do
        local hop = size - counter - 1
        if host.route_account(hop) ~= -1 then
            local i = host.route_computer(hop)
            if i < 0 then error("Unresolved security reset target") end
            if reset(i) then host.lost_login(i) end
        end
    end
    return nil
end
return {sweep=sweep, check=check, disconnect=disconnect,
    change_codes=function(i) reset(i); return nil end,
    next_deadline=function(date, initial) return initial and date or date + 480 * 60 end}
