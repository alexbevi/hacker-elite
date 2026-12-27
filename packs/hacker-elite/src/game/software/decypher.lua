-- SPDX-License-Identifier: GPL-3.0-or-later
-- Numeric stores and lock comparison: docs/evidence/criminal-authentication.md.
local number, integer = host.ext_number, host.ext_integer
local add, sub, mul, div = host.ext_add, host.ext_sub, host.ext_mul, host.ext_div
local compare = host.ext_compare
local function truncate(value)
    -- Masked native FISTP returns integer indefinite when truncation cannot fit.
    if compare(value, number(2147483648.0)) >= 0 or compare(value, number(-2147483649.0)) <= 0 then
        return -2147483648
    end
    return host.ext_truncate(value)
end
local function variance(base)
    local sum, last = 0.0
    for _ = 1, 12 do
        last = add(mul(integer(host.random31()), number(0x1p-31)), number(sum))
        sum = host.ext_store_float(last)
    end
    local normal = add(mul(div(integer(15), integer(3)), sub(last, integer(6))), integer(0))
    if compare(normal, integer(-15)) < 0 then normal = integer(-15)
    elseif compare(normal, integer(15)) > 0 then normal = integer(15) end
    return truncate(mul(integer(base), div(add(normal, integer(100)), integer(100))))
end
return {
    target = function(difficulty, monitor)
        local nominal = truncate(mul(integer(difficulty), integer(42)))
        host.required(variance(nominal), monitor)
        return nil
    end,
    advance = function(required, completed, units, version, locked)
        local increment = truncate(mul(integer(units), number(version)))
        local next = (completed + increment + 2147483648) % 4294967296 - 2147483648
        if next >= required then host.publish(next, "complete", 420); return nil end
        local percent = required == 0 and -2147483648 or
            truncate(div(mul(integer(next), integer(100)), integer(required)))
        if percent >= 100 then error("Decypher lock threshold cannot progress") end
        while locked < 420 and compare(div(mul(integer(locked), integer(100)), integer(420)), integer(percent)) <= 0 do
            locked = locked + 1
        end
        host.publish(next, "progress", locked)
        return nil
    end,
}
