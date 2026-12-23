-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    available = function(cash, principal, credit_rating)
        return 100 * credit_rating
    end,
    credit_change = function(amount)
        return -(amount // 100)
    end
}
