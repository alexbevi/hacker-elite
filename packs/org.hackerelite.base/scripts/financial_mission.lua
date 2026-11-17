-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    evaluate = function(recipient, body, contact, description, bank, account, mode, receiver)
        if recipient ~= contact or not host.contains(body, description) then return "unmatched" end
        if not host.account_known() then return "unsupported" end
        if mode == "TraceTransfer" then
            return host.ascii_contains(body, receiver) and "completed" or "not-responsible"
        end
        local value
        if mode == "Balance" then value = host.balance()
        elseif mode == "Loan" then value = host.loan()
        else return "unsupported" end
        if host.contains(body, tostring(value)) then return "completed" end
        return "inaccurate"
    end,
}
