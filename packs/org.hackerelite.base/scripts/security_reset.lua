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
local function password()
    local pool = words()
    if #pool[host.random(1, #pool)] > 8 then error("Discarded password exceeds native capacity") end
    local value, buffer = pool[host.random(1, #pool)], {}
    for i = 1, 8 do buffer[i] = string.byte(value, i) or 0 end
    for _ = 1, host.random(0, 4) do
        local index = host.random(1, 8)
        buffer[index] = 97 + host.random(0, 25)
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
local function sweep()
    local root
    for i = 0, host.computer_count() - 1 do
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
        if not host.computer_running(i) then error("Offline recovery is unsupported") end
        for s = 0, host.system_count(i) - 1 do
            if not host.system_enabled(i, s) then reset(i); break end
        end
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
return {sweep=sweep, disconnect=disconnect,
    next_deadline=function(date, initial) return initial and date or date + 480 * 60 end}
