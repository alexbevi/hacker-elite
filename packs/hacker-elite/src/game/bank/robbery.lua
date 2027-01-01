-- SPDX-License-Identifier: GPL-3.0-or-later
return {evaluate=function(source_bank, source_account, destination_bank, destination_account, amount)
    local amount_text = tostring(amount)
    local function scan(side, kind, bank, account)
        local state = host.account_state(side)
        if state == "unavailable" then return "unsupported" end
        if state == "missing" then return "clear" end
        for i = 0, host.log_count(side) - 1 do
            if host.log_exists(side, i) and host.log_type(side, i) == kind and
               (host.log_data_mask(side, i) & 3) == 3 then
                local counterpart = host.log_data(side, i, 0)
                if host.contains(counterpart, bank) and host.contains(counterpart, account) and
                   host.log_data(side, i, 1) == amount_text then return "caught" end
            end
        end
        return "clear"
    end
    local result = scan(0, 6, destination_bank, destination_account)
    if result ~= "clear" then return result end
    return scan(1, 7, source_bank, source_account)
end}
