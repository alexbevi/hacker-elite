-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native rules and standalone preparation order: docs/evidence/financial-missions.md.
local identity = "org.hackerelite.base:world.population.identity"
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local truncate, compare, store = host.ext_truncate, host.ext_compare, host.ext_store_float
local three, six
local function read_tokens(bytes, remove_last)
    local values, start = {}, nil
    for i = 1, #bytes + 1 do
        local b = string.byte(bytes, i)
        if b == 0 then error("NUL in financial token pool") end
        if b == nil or b == 32 or (b >= 9 and b <= 13) then
            if start then values[#values + 1] = string.sub(bytes, start, i - 1); start = nil end
        elseif not start then start = i end
    end
    if remove_last then table.remove(values) end
    return values
end
local function tokens(path, remove_last)
    local values = read_tokens(host.resource(path), remove_last)
    if #values == 0 then error("Empty financial token pool") end
    return values
end
local function scaled_draw(bound)
    return (host.random(0, 0x7fffffff) * bound) >> 31
end

local function password(words)
    local capacity = 100 * ((#words + 99) // 100)
    local slot
    repeat slot = scaled_draw(capacity) + 1 until slot <= #words
    return words[slot]
end
local function normal(mean, variation)
    local sum, last = 0.0
    for _ = 1, 12 do
        -- A binary32 sum plus this 31-bit fraction is exact in binary64.
        last = sum + host.random31() * 0x1p-31
        sum = store(number(last))
    end
    mean, variation = number(mean), number(variation)
    local value = add(mul(div(variation, three), sub(number(last), six)), mean)
    local low, high = sub(mean, variation), add(mean, variation)
    if compare(value, low) < 0 then value = low end
    if compare(value, high) > 0 then value = high end
    return value
end
local function location()
    local x, y
    for _ = 1, 33 do
        repeat
            x, y = scaled_draw(593), scaled_draw(314)
        until host.land(x, y)
        if not host.occupied(x, y, 1) then break end
    end
    local d, c, b, a = scaled_draw(1000), scaled_draw(1000), scaled_draw(1000), scaled_draw(1000)
    return string.format("%d.%d.%d.%d", a, b, c, d), x, y
end
local function signed32(value) return ((value + 0x80000000) & 0xffffffff) - 0x80000000 end
local function quotient(value, divisor)
    if value < 0 then return -((-value) // divisor) end
    return value // divisor
end
local function initialize(registered_name, initial)
    host.world()
    if host.current_bank() == "" then return nil end
    three, six = integer(3), integer(6)
    host.reference_current()
    local a_path, b_path = "data/companya.txt", "data/companyb.txt"
    local a, b
    local shared = host.opening_company_naming_pool
    if shared then
        a = read_tokens(shared("prefixes"))
        b = read_tokens(shared("suffixes"))
        if #b == 0 then error("Empty opening company suffix pool") end
    else
        a, b = tokens(a_path, true), tokens(b_path, true)
    end
    local words = tokens("data/wordlist.txt", false)
    local used = {}
    for i = 0, host.company_count() - 1 do used[host.company_name(i)] = true end
    local function choices()
        local result = {}
        for ai, av in ipairs(a) do
            local endings = {}
            for _, bv in ipairs(b) do
                if not used[av .. " " .. bv] then endings[#endings + 1] = bv end
            end
            if #endings > 0 then result[#result + 1] = {ai, endings} end
        end
        return result
    end
    local function unused_name()
        local available = choices()
        if #available == 0 then a = tokens(a_path, true); available = choices() end
        if #available == 0 then error("Financial company names are exhausted") end
        local entry = available[scaled_draw(#available) + 1]
        local value = a[entry[1]] .. " " .. entry[2][scaled_draw(#entry[2]) + 1]
        if #value > 63 then error("Financial company name exceeds native capacity") end
        table.remove(a, entry[1])
        return value
    end
    local function name(keep)
        if not shared then return unused_name() end
        if #a == 0 then a = tokens(a_path, true) end
        local ai = scaled_draw(#a) + 1
        local bi = scaled_draw(#b) + 1
        local value = a[ai] .. " " .. b[bi]
        if #value > 63 then error("Financial company name exceeds native capacity") end
        table.remove(a, ai)
        if keep and used[value] then return unused_name() end
        return value
    end
    local function complex_password()
        if #password(words) > 8 then error("Discarded financial password exceeds native capacity") end
        local word, buffer = password(words), {}
        for i = 1, 8 do buffer[i] = string.byte(word, i) or 0 end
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
    local function computer(address, raw_name, company, x, y, kind, speed, action, difficulty)
        host.computer(address, raw_name, company, identity, identity, x, y, true, 1, true,
            kind, speed, action, difficulty, true, true)
        host.revelation_version(address, 0.0)
    end
    for _ = 1, 7 do
        name()
        local company = name(true)
        used[company] = true
        local size = truncate(number(store(normal(4.0, 4.0))))
        local growth = truncate(number(store(normal(10.0, 20.0))))
        local alignment = truncate(normal(0.0, 50.0))
        local public, px, py = location()
        computer(public, company .. " Public Access Server", company, px, py, 1,
            truncate(normal(-1.0, -0x1.99999ap-4)), 0, 0)
        host.company(company, "internal@" .. company .. ".net", public, 3, size, growth, alignment, false)
        if host.create_internal_services then
            host.create_internal_services(company)
        else
            local internal, ix, iy = location()
            local speed = truncate(normal(15.0, 1.5))
            local difficulty = truncate(normal(45.0, 6.75))
            computer(internal, company .. " Internal Services Machine", company, ix, iy, 2,
                speed, size < 5 and 3 or size < 12 and 5 or 9, difficulty)
            for _, system in ipairs({{1, 4}, {8, 1}, {10, 2}}) do
                if size > system[1] then
                    host.system(internal, system[2], math.max(1, math.min(5, (size - system[1]) // 3)), true)
                end
            end
            host.bank(internal, truncate(normal(100.0, 40.0)))
            host.account(internal, "admin", password(words), 1)
        end
        host.create_mainframe(company)
        host.create_lan(company)
        host.initialize_stock(company)
        if host.create_public_bank then
            host.create_public_bank(company)
        else
            local bank, bx, by = location()
            local previous = scaled_draw(999999)
            computer(bank, company .. " International Bank", company, bx, by, 8, 5, 9, 100)
            host.system(bank, 1, 5, true)
            host.system(bank, 4, 5, true)
            host.financial_bank(bank, previous)
            complex_password()
        end
    end
    for i = 0, host.person_count() - 1 do host.financial_record(host.person_id(i), initial) end
    return nil
end
local function generate(registered_name, id, initial)
    host.world()
    three, six = integer(3), integer(6)
    local words = tokens("data/wordlist.txt", false)
    local banks = {}
    local bank_at = host.financial_index_host or host.financial_host
    local function refresh_banks()
        banks = {}
        for i = 0, host.financial_count() - 1 do
            local bank = bank_at(i)
            if host.financial_flag(bank, "targetable") and host.financial_flag(bank, "running") and
                    host.financial_text(bank, "company") ~= "Government" then banks[#banks + 1] = bank end
        end
    end
    local owners
    local function random_bank()
        if #banks > 0 then return banks[scaled_draw(#banks) + 1] end
        if not host.public_bank then error("No supported financial bank") end
        if not owners then
            local excluded = {Player=true, Government=true, Uplink=true, ["Sample Company"]=true,
                ARC=true, Arunmor=true, ["Darwin Research Associates"]=true}
            local eligible = false
            owners = {}
            for i = 0, host.company_count() - 1 do
                local index = host.company_index(i)
                local name = host.company_name(index)
                owners[i + 1] = not excluded[name] and host.company_type(index) ~= 0 and name
                eligible = eligible or owners[i + 1]
            end
            if not eligible then error("No eligible company for a financial bank") end
        end
        local owner
        repeat owner = owners[scaled_draw(#owners) + 1] until owner
        local address = host.public_bank(owner)
        refresh_banks()
        return address
    end
    refresh_banks()
    local history_end = host.date(2010, 3, 24, 0, 0, 0)
    local history_start = initial and host.date(2010, 2, 24, 0, 0, 0) or host.world_date()
    local bank = random_bank()
    local credit = truncate(normal(10.0, 10.0))
    local factor = store(normal(1000.0, 500.0))
    local loan = 0
    if credit < 10 then loan = math.max(0, quotient(truncate(mul(normal(10.0-credit, 5.0), number(1000.0))), 100) * 100) end
    local secret = password(words)
    local account = host.financial_previous(bank)
    repeat account = signed32(account + scaled_draw(999999)) until not host.financial_has(bank, account)
    local cash = truncate(mul(integer(credit - 6), number(factor)))
    host.financial_account(bank, id, account, secret, 3, signed32(cash + loan), loan)
    host.financial_person(id, credit, 0)
    local balance = host.financial_value(bank, account, "balance")
    if balance > 0 then
        local mean = store(mul(integer(balance), number(0x1.333334p-2)))
        local variation = store(mul(integer(balance), number(0x1.99999ap-3)))
        local date = history_start
        while date < history_end do
            local receiver = random_bank()
            local count = host.financial_accounts(receiver)
            if count > 0 then
                local target = host.financial_number(receiver, scaled_draw(count))
                if host.financial_owner(receiver, target) ~= registered_name and
                    (receiver ~= bank or target ~= account) then
                    local amount = quotient(truncate(normal(mean, variation)), 50) * 50
                    if amount > 0 then
                        local actor = host.person_name(id)
                        host.financial_log(bank, account, date, bank, actor, 6, 0,
                            receiver .. " " .. target, tostring(amount), actor)
                        host.financial_log(receiver, target, date, bank, actor, 7, 0,
                            bank .. " " .. account, tostring(amount), actor)
                    end
                end
            end
            local days = scaled_draw(14)
            local hours = scaled_draw(24)
            local minutes = scaled_draw(60)
            date = host.advance_date(date, days, hours, minutes)
        end
    end
    return nil
end
return {initialize=initialize, generate=generate}
