-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native creation and supported startup order: docs/evidence/criminal-records.md.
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
local function position()
    local x, y
    for _ = 1, 33 do
        repeat
            x = (host.random(0, 0x7fffffff) * 593) >> 31
            y = (host.random(0, 0x7fffffff) * 314) >> 31
        until host.land(x, y)
        if not host.occupied(x, y, 1) then break end
    end
    return x, y
end
local function initialize(registered_name)
    host.world()
    if not host.company_exists("Government") then return nil end
    local address, x, y = "785.234.87.124", position()
    local text = "org.hackerelite.base:world.population.identity"
    host.computer(address, "Global Criminal Database", "Government", text, text,
        x, y, true, 1, false, 0, 10, 9, 180, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 1, true)
    host.system(address, 4, 1, true)
    host.cypher(address, 180)
    host.account(address, "admin", password(), 1)
    host.account(address, "readwrite", password(), 2)
    host.account(address, "readonly", password_word(), 4)
    host.criminal(address)
    for i = 0, host.person_count() - 1 do host.criminal_record(host.person_id(i), "Name") end
    if not host.registration_pending then
        local player = host.criminal_registered_record("Name")
        if host.legacy_convictions_known() then
            host.record_field(address, player, "Convictions", host.legacy_convictions())
        end
    end
    return nil
end
return {initialize=initialize}
