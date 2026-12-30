-- SPDX-License-Identifier: GPL-3.0-or-later

local size = 100

local function amount(units)
    return size * units
end

local function count(amount)
    return amount // size
end

local function whole(amount)
    return amount % size == 0
end

local function repayment(amount, principal)
    return whole(amount) or amount == principal
end

return {amount = amount, count = count, whole = whole, repayment = repayment}
