-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    allows = function(amount, cash, principal)
        return amount > 0 and amount <= cash and amount <= principal
    end
}
