-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    allows = function(amount, cash, principal)
        return amount > 0 and amount <= principal and (amount % 100 == 0 or amount == principal)
    end,
    credit_change = function(amount)
        return amount // 100
    end
}
