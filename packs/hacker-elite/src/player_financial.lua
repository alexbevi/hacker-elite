-- SPDX-License-Identifier: GPL-3.0-or-later
local function wrap(value)
    return ((value + 0x80000000) & 0xffffffff) - 0x80000000
end
return {
    prepare = function(new_session)
        if host.financial_known() and not host.links_known() then
            for index = 0, host.account_count() - 1 do host.link(index) end
        end
        return nil
    end,
    balance = function()
        local result = 0
        for index = 0, host.linked_count() - 1 do
            result = wrap(result + host.linked_balance(index))
        end
        return result
    end,
}
