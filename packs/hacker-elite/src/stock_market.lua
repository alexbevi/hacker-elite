-- SPDX-License-Identifier: GPL-3.0-or-later
local function i32(value)
    return ((value + 0x80000000) & 0xffffffff) - 0x80000000
end

return {
    register = function(name, password, confirmation)
        if password ~= confirmation then return false end
        host.accept(host.utf8_prefix(name, 32), host.utf8_prefix(password, 32), 3)
        return true
    end,
    trade = function(buy, shares, paid, quote)
        local delta = buy and 10 or -10
        local cost = i32(quote * delta)
        if buy then
            if host.balance() < cost then return "insufficient-funds" end
            host.settle(i32(shares + delta), i32(paid + cost), i32(-cost))
        else
            if shares <= 0 then return "no-shares" end
            host.settle(i32(shares + delta), host.retained_cost(paid, delta, shares), i32(-cost))
        end
        return "executed"
    end
}
