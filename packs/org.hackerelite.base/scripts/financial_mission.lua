-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    evaluate = function(recipient, body, contact, description, bank, account, mode)
        if recipient ~= contact or not host.contains(body, description) then return "unmatched" end
        if not host.account_known() then return "unsupported" end
        local value
        if mode == "Balance" then value = host.balance()
        elseif mode == "Loan" then value = host.loan()
        else return "unsupported" end
        if host.contains(body, tostring(value)) then return "completed" end
        return "inaccurate"
    end,
}
