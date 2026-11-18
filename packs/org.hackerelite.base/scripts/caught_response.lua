-- SPDX-License-Identifier: GPL-3.0-or-later
return {respond=function(action, player, now, size)
    if action & 2 ~= 0 then
        host.warning("org.hackerelite.base:caught.warning.subject", "org.hackerelite.base:caught.warning.body")
        host.change_codes()
    end
    if action & 4 ~= 0 then
        if player then
            local amount = (((size // 10 + 1) * 1000 + 0x80000000) & 0xffffffff) - 0x80000000
            local due = ((now + 10080 * 60) // 86400) * 86400
            host.fine(amount, due, "org.hackerelite.base:caught.fine.offence")
        end
        host.change_codes()
    end
    return "prepared"
end}
