-- SPDX-License-Identifier: GPL-3.0-or-later
local function wrap(value)
    return ((value + 0x80000000) & 0xffffffff) - 0x80000000
end

local function evidence(side, kind, bank, account, amount)
    for i = 0, host.log_count(side) - 1 do
        if host.log_exists(side, i) and host.log_type(side, i) == kind then
            if (host.log_data_mask(side, i) & 3) ~= 3 then
                return "unsupported"
            end
            local counterpart = host.log_data(side, i, 0)
            if host.contains(counterpart, bank) and host.contains(counterpart, tostring(account)) and
                    host.log_data(side, i, 1) == tostring(amount) then
                return "completed"
            end
        end
    end
    return "absent"
end

return {
    evaluate = function(source, source_account, destination, destination_account, amount, source_balance, destination_balance)
        if not host.known("source") or not host.known("destination") then return "unsupported" end
        local result = evidence("source", 6, destination, destination_account, amount)
        if result ~= "absent" then return result end
        result = evidence("destination", 7, source, source_account, amount)
        if result ~= "absent" then return result end
        local current_source, current_destination = host.balance("source"), host.balance("destination")
        if current_source <= wrap(source_balance - amount) and
                current_destination >= wrap(destination_balance + amount) then return "completed" end
        if current_source == source_balance or current_destination == destination_balance then return "not-transferred" end
        return "incorrect-amount"
    end
}
