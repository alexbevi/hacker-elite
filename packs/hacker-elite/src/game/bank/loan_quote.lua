-- SPDX-License-Identifier: GPL-3.0-or-later

local credit = (...)["credit-units"]

local function compose(ceiling)
    return credit.amount(credit.count(ceiling))
end

local function allows(amount, principal, borrowing)
    if borrowing then return credit.whole(amount) end
    return credit.repayment(amount, principal)
end

return {compose = compose, allows = allows}
