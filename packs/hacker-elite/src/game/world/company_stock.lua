-- SPDX-License-Identifier: GPL-3.0-or-later

local imports = ...
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local compare = host.ext_compare
local monthly_days, growth_spread = 30, 20

local function truncate(value)
    if compare(value, number(2147483648.0)) >= 0 or compare(value, number(-2147483649.0)) <= 0 then
        return -2147483648
    end
    return host.ext_truncate(value)
end

local function variance(base, spread)
    local sum, last = 0.0
    local unit = number(0x1p-31)
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), unit), number(sum))
        sum = host.ext_store_float(last)
    end
    local change = mul(div(integer(spread), integer(3)), sub(last, integer(6)))
    if compare(change, integer(-spread)) < 0 then change = integer(-spread) end
    if compare(change, integer(spread)) > 0 then change = integer(spread) end
    return truncate(mul(integer(base), div(add(change, integer(100)), integer(100))))
end

local function grow(month, days, size, growth)
    local fraction = div(integer(days), integer(90))
    local scale = div(add(mul(fraction, integer(growth)), integer(100)), integer(100))
    local next_size = truncate(mul(scale, integer(size)))
    host.quote(month, math.max(1, variance(next_size, 30)))
    for distance = 1, 11 do
        local at = (month - distance) % 12
        if host.price(at) ~= 0 then break end
        local draw = host.random31()
        -- Native RandomNumber still draws at a nonpositive bound and returns bound - 1.
        local price = next_size <= 0 and ((next_size - 1 + 0x80000000) & 0xffffffff) - 0x80000000
            or (next_size * draw) // 2147483648
        host.quote(at, price)
    end
    if host.active_month then host.active_month(month) end
    return next_size
end

local function advance(growth)
    host.grow_company(monthly_days)
    return variance(growth, growth_spread)
end

local function apply(company_count)
    local order = imports.name_tree.preorder(company_count, host.company_compare)
    for _, index in ipairs(order) do
        local growth = host.growth_rate(index)
        host.grow_stock(index, monthly_days)
        host.set_growth_rate(index, variance(growth, growth_spread))
    end
    return nil
end

local function next_deadline(date, initial)
    if initial then return date end
    local day = 86400
    local month = 30 * day
    return date - (date % month // day) * day + month
end

local function seed_allowed(company_count, history_count)
    return company_count > 0 and history_count == company_count
end

return {grow = grow, apply = apply, advance = advance, next_deadline = next_deadline, seed_allowed = seed_allowed}
