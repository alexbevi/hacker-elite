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
local months = {"January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"}
local function created()
    return string.format("%02d:%02d.%02d, %d %s %d", host.date_part("hour"), host.date_part("minute"),
        host.date_part("second"), host.date_part("day"), months[host.date_part("month")], host.date_part("year"))
end
local function initialize(new_world)
    if not host.has_world() then error("Initialized computers require company preparation") end
    local phase = host.opening_phase and host.opening_phase()
    local public, internal, test = "234.773.0.666", "128.185.0.8", "128.185.0.4"
    local function company(name, mailbox, public_host)
        if not host.has_company(name) then host.company(name, mailbox, public_host, 0, 0, 0, 0, false) end
    end
    local function computer(role, address, name, owner, kind, speed, action, difficulty)
        if not host.host_exists(address) then return false end
        host.role(role, address)
        if host.has_computer(address) then return false end
        host.computer(address, name, owner, kind, speed, action, difficulty, true, true, false)
        host.revelation_version(address, 0.0)
        return true
    end
    if phase ~= "services" then
        company("Player", "", "")
        computer("gateway", "127.0.0.1", "Gateway", "Player", 0, 0, 0, 0)
        if phase == "gateway" then return nil end
    end
    company("Government", "", "")
    company("Uplink", "internal@Uplink.net", host.host_exists(public) and public or "")
    computer("internic", "458.615.48.651", "InterNIC", "Government", 0, 15, 3, 0)
    computer("uplink-public", public, "Uplink Public Access Server", "Uplink", 0, -1, 0, 0)
    if computer("uplink-internal", internal, "Uplink Internal Services System", "Uplink", 0, 5, 9, 300) then
        for _, kind in ipairs({1, 2, 4}) do host.system(internal, kind, 5, true) end
        host.account(internal, "admin", password(), 1)
        local name = host.agent_name()
        host.account(internal, name, host.agent_code(), 5)
        host.account_field(internal, name, "Account Number", tostring(host.account_number()))
        if new_world then host.account_field(internal, name, "Created", created()) end
    end
    if computer("uplink-test", test, "Uplink Test Machine", "Uplink", 0, 30, 1, 30) then
        host.system(test, 4, 1, true)
        host.account(test, "admin", "rosebud", 1)
    end
    local bank = host.bank_address()
    if computer("player-bank", bank, "Uplink International Bank", "Uplink", 8, 5, 9, 100) then
        for _, kind in ipairs({1, 4}) do host.system(bank, kind, 5, true) end
        local number = tostring(host.account_number())
        host.account(bank, number, host.agent_code(), 3)
        host.account_field(bank, number, "Account Number", number)
    end
    return nil
end
local function password_challenges(count)
    for i = 0, count - 1 do
        local kind = host.password_kind(i)
        if kind == "internic" then
            local pool = words()
            host.password(i, pool[host.random(1, #pool)], 70)
        elseif kind == "bank" then host.password(i, password(), 300)
        else error("Unknown password challenge kind") end
    end
    return nil
end
return {initialize=initialize, administration_cypher=function() return 300 end, password_challenges=password_challenges}
