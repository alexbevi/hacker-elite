-- SPDX-License-Identifier: GPL-3.0-or-later
return {
    generate = function(_, id, initial)
        assert(initial and host.financial_index_host)
        host.world()
        local banks = {}
        for i = 0, host.financial_count() - 1 do
            local bank = host.financial_index_host(i)
            if host.financial_flag(bank, "targetable") and host.financial_flag(bank, "running")
                    and host.financial_text(bank, "company") ~= "Government" then
                banks[#banks + 1] = bank
            end
        end
        local bank = banks[1 + (id - 1) % #banks]
        host.financial_account(bank, id, host.financial_previous(bank) + 1, "fixture", 3, 700, 100)
        host.financial_person(id, 13, 0)
        return nil
    end
}
