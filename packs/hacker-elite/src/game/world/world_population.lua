-- SPDX-License-Identifier: GPL-3.0-or-later
-- Supported cohort and startup differences: docs/evidence/academic-records.md.
local identity = "hacker-elite:world.population.identity"
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local truncate, compare = host.ext_truncate, host.ext_compare

local function tokens(bytes, remove_last)
    local result, start = {}, nil
    for i = 1, #bytes + 1 do
        local b = string.byte(bytes, i)
        local space = b == nil or b == 32 or (b >= 9 and b <= 13)
        if space then
            if start then result[#result + 1] = string.sub(bytes, start, i - 1); start = nil end
        elseif not start then start = i end
    end
    if remove_last then table.remove(result) end
    return result
end
local function resource_tokens(path, remove_last)
    local result = tokens(host.resource(path), remove_last)
    if #result == 0 then error("Empty company-world token pool") end
    return result
end

local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function password_word(words)
    local capacity = ((#words + 99) // 100) * 100
    local slot
    repeat slot = scaled_draw(capacity) + 1 until slot <= #words
    return words[slot]
end

local function normal(mean, variation)
    local sum, last = 0.0
    local scale = number(0x1p-31)
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), scale), number(sum))
        sum = host.ext_store_float(last)
    end
    mean, variation = number(mean), number(variation)
    local value = add(mul(div(variation, integer(3)), sub(last, integer(6))), mean)
    local low, high = sub(mean, variation), add(mean, variation)
    if compare(value, low) < 0 then value = low end
    if compare(value, high) > 0 then value = high end
    return value
end

local function position()
    local x, y
    for _ = 1, 33 do
        repeat
            x, y = scaled_draw(593), scaled_draw(314)
        until host.land(x, y)
        if not host.occupied(x, y, 1) then break end
    end
    return x, y
end
local function location()
    local x, y = position()
    local d, c, b, a = scaled_draw(1000), scaled_draw(1000), scaled_draw(1000), scaled_draw(1000)
    return string.format("%d.%d.%d.%d", a, b, c, d), x, y
end

local function creation_context(dynamic)
    local known = host.naming_known()
    local function naming_pool(kind, path)
        local result = known and tokens(host.naming_pool(kind), false) or {}
        if #result == 0 then result = resource_tokens(path, true) end
        return result
    end
    local forenames = naming_pool("forenames", "data/fornames.txt")
    local surnames = naming_pool("surnames", "data/surnames.txt")
    local aliases = naming_pool("aliases", "data/agentaliases.txt")
    local function name()
        if #surnames == 0 then surnames = resource_tokens("data/surnames.txt", true) end
        local first = scaled_draw(#forenames) + 1
        local last = scaled_draw(#surnames) + 1
        local result = forenames[first] .. " " .. table.remove(surnames, last)
        if #result > 127 then error("Person name exceeds native capacity") end
        return result
    end
    local function alias()
        if #aliases == 0 then aliases = resource_tokens("data/agentaliases.txt", true) end
        local result = table.remove(aliases, scaled_draw(#aliases) + 1)
        if #result > 63 then error("Agent handle exceeds native capacity") end
        return result
    end
    local function computer(address, raw_name, owner, x, y, listed, targetable, kind, speed, action, difficulty)
        host.computer(address, raw_name, owner, identity, identity, x, y, listed, 1, targetable,
            kind, speed, action, difficulty, true, true)
        host.revelation_version(address, 0.0)
    end

    local function devices(person_name)
        local home, hx, hy = location()
        host.company(person_name, "", "", 0, 0, 0, 0, false)
        if dynamic then
            host.company_administrator(person_name, "Unlisted")
            host.company_managing_director(person_name, "Unlisted")
        end
        computer(home, person_name .. "'s Personal Computer", person_name, hx, hy, false, false, 16, 0, 1, 0)
        local fx, fy = position()
        local digits = {}
        for i = 10, 1, -1 do digits[i] = scaled_draw(10) end
        local phone = "(0" .. table.concat(digits, "", 1, 4) .. ")" .. table.concat(digits, "", 5, 10)
        computer(phone, person_name .. "'s Voice Phone System", person_name, fx, fy, false, false, 32, 0, 1, 0)
        return home, phone
    end
    local function capture()
        host.capture_naming_pools(table.concat(forenames, "\n"), table.concat(surnames, "\n"), table.concat(aliases, "\n"))
    end
    return name, alias, devices, computer, capture
end
local function spawn(name, alias, devices, agent)
    if agent then name() end
    local person_name = name()
    local handle
    if agent then alias(); handle = alias() end
    local home, phone = devices(person_name)
    local age = truncate(normal(30.0, agent and 10.0 or 20.0))
    local photo = scaled_draw(21)
    local voice = scaled_draw(4) + 1
    local rank = agent and truncate(normal(7.0, 7.0)) or nil
    local id = host.person(person_name, age, home, home, phone, photo, voice, true)
    if agent then host.agent(id, handle, rank) end
    return id
end
local function open_record_databases()
    if host.open_criminal_database then
        host.open_criminal_database()
        host.open_social_security_database()
        return true
    end
    return host.open_record_worlds and host.open_record_worlds()
end

local function initialize(registered_name)
    if host.open_gateway then host.open_gateway() end
    host.world()
    local name, alias, devices, computer, capture = creation_context(false)
    local passwords = resource_tokens("data/wordlist.txt", false)

    local government = "Government"
    local public, px, py = location()
    computer(public, government .. " Public Access Server", government, px, py, true, true,
        1, truncate(normal(-1.0, -0x1.99999ap-4)), 0, 0)
    host.company(government, "internal@Government.net", public, 1, 5, 10, -20, false)
    if host.create_internal_services then
        host.create_internal_services(government)
    else
        local internal, ix, iy = location()
        local speed = truncate(normal(15.0, 1.5))
        local difficulty = truncate(normal(45.0, 6.75))
        computer(internal, government .. " Internal Services Machine", government, ix, iy, true, true,
            2, speed, 5, difficulty)
        host.system(internal, 4, 1, true)
        host.bank(internal, truncate(normal(100.0, 40.0)))
        host.account(internal, "admin", password_word(passwords), 1)
    end
    if host.create_mainframe then host.create_mainframe(government) end
    if host.create_lan then host.create_lan(government) end
    if host.initialize_stock then host.initialize_stock(government) end

    local opening_records = open_record_databases()
    local academic = "443.65.765.2"
    local ax, ay = position()
    computer(academic, "International Academic Database", government, ax, ay, true, false, 0, 35, 3, 90)
    host.system(academic, 4, 1, true)
    host.account(academic, "admin", password_word(passwords), 1)
    host.account(academic, "readwrite", password_word(passwords), 2)
    host.account(academic, "readonly", password_word(passwords), 4)
    host.academic(academic)

    if host.open_fixed_services then host.open_fixed_services() end
    if host.open_public_connection then host.open_public_connection() end
    if host.open_companies then host.open_companies() end
    local has_opening_banks = host.open_financial_world and host.open_financial_world()
    local function generate_person(agent)
        local id = spawn(name, alias, devices, agent)
        if opening_records then
            host.opening_social_record(id, "Social Security")
            host.opening_criminal_record(id, "Name")
        end
        host.academic_record(id)
        if has_opening_banks then host.opening_financial_record(id) end
    end
    for _ = 1, 50 do generate_person(false) end
    for _ = 1, 30 do generate_person(true) end
    if not host.registration_pending then host.registered_record() end
    capture()
    return nil
end
local function create(kind)
    host.world()
    if kind ~= "person" and kind ~= "agent" then error("Unknown person kind") end
    local name, alias, devices, _, capture = creation_context(true)
    local id = spawn(name, alias, devices, kind == "agent")
    host.person_status(id, 0)
    host.social_record(id, "Social Security")
    host.criminal_record(id, "Name")
    host.academic_record(id)
    host.financial_record(id)
    capture()
    return id
end
local function social_security(registered_name)
    host.world()
    if not host.company_exists("Government") then return nil end
    local passwords = resource_tokens("data/wordlist.txt", false)
    local address, x, y = "653.76.235.432", position()
    host.computer(address, "International Social Security Database", "Government", identity, identity,
        x, y, true, 1, false, 0, 15, 5, 120, true, true)
    host.revelation_version(address, 0.0)
    host.system(address, 1, 1, true)
    host.system(address, 4, 1, true)
    for _, account in ipairs({{"admin", 1}, {"readwrite", 2}, {"readonly", 4}}) do
        host.account(address, account[1], password_word(passwords), account[2])
        host.account_field(address, account[1], "Social Security", "-1")
    end
    host.social(address)
    for i = 0, host.person_count() - 1 do host.social_record(host.person_id(i), "Social Security") end
    if not host.registration_pending then host.social_registered_record("Name") end
    return nil
end
return {initialize=initialize, social_security=social_security, create=create}
