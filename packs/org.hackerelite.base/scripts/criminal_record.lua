-- SPDX-License-Identifier: GPL-3.0-or-later
-- Raw convictions are game data; screen captions belong to the catalog.
local ordinary = {
    [0] = "Murder", [1] = "Armed Robbery", [2] = "Robbery", [3] = "Petty theft",
    [8] = "Disturbing the peace", [9] = "Reckless driving", [10] = "Man-slaughter",
    [11] = "G-B-H", [12] = "Rape",
}
local agent = {
    [0] = "High tech fraud", [1] = "Willful destruction of data", [2] = "Theft of sensitive data",
    [3] = "Unlawful access of classified data",
    [8] = "Falsifying academic results", [9] = "Illegal modification of credit rating",
    [10] = "Illegally transfering funds", [11] = "Credit card fraud", [12] = "Destruction of financial data",
}
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul = host.ext_add, host.ext_sub, host.ext_mul
local truncate, compare = host.ext_truncate, host.ext_compare

local function conviction_id()
    local sum, last = 0.0
    local scale = number(0x1p-31)
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), scale), number(sum))
        sum = host.ext_store_float(last)
    end
    local value = add(mul(integer(2), sub(last, integer(6))), integer(6))
    if compare(value, integer(0)) < 0 then value = integer(0) end
    if compare(value, integer(12)) > 0 then value = integer(12) end
    return truncate(value)
end

local function scaled_draw(bound)
    return (host.random31() * bound) >> 31
end

local function generate(name, age, rating)
    local rows = {}
    if scaled_draw(100) < (rating == 0 and 20 or 40) then
        local count, pool
        if rating == 0 then
            count, pool = scaled_draw(4) + age // 10, ordinary
        else
            count, pool = rating + scaled_draw(2), agent
            -- The native integer addition wraps before its positive-count guard.
            if count >= 0x80000000 then count = count - 0x100000000 end
        end
        for _ = 1, count do
            local id = conviction_id()
            if id < 0 or id > 12 then error("Unknown conviction ID") end
            if pool[id] then rows[#rows + 1] = pool[id] .. "\n" end
        end
    end
    host.field("Name", name)
    host.field("Convictions", #rows == 0 and "None" or table.concat(rows))
    return nil
end

local function registered(name)
    host.field("Name", name)
    host.field("Convictions", "None")
    return nil
end
return {generate=generate, registered=registered}
