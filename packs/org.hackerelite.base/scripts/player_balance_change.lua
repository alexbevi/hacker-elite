-- SPDX-License-Identifier: GPL-3.0-or-later
-- Person::ChangeBalance: docs/evidence/fines.md.
return {changed=function(amount, balance)
    if amount < 0 and balance < 0 then
        local due = ((host.date() + 10080 * 60) // 86400) * 86400
        host.fine(500, due, "org.hackerelite.base:bank.overdraft.offence")
    end
    return nil
end}
