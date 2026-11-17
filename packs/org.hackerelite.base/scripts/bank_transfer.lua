-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    evaluate = function(amount, financial_known, source_known, destination_known, source_balance, destination_balance,
                        source_writable, destination_writable)
        if not financial_known then return "unsupported" end
        if not source_known or not destination_known or amount <= 0 or source_balance < amount then
            return "refused"
        end
        if not source_writable or not destination_writable then return "unsupported" end
        return "transferred"
    end,
}
