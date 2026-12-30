-- SPDX-License-Identifier: GPL-3.0-or-later

local credit = (...)["credit-units"]

return {
    allows = function(amount, cash, principal)
        return amount > 0 and amount <= principal and (credit.whole(amount) or amount == principal)
    end,
    credit_change = function(amount)
        return credit.count(amount)
    end
}
