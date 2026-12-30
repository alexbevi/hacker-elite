-- SPDX-License-Identifier: GPL-3.0-or-later

local credit = (...)["credit-units"]

return {
    available = function(cash, principal, credit_rating)
        return credit.amount(credit_rating)
    end,
    credit_change = function(amount)
        return -(credit.count(amount))
    end
}
