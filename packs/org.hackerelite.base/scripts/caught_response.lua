-- SPDX-License-Identifier: GPL-3.0-or-later
local function respond(action, player, now, size)
    if action & 2 ~= 0 then
        host.warning("org.hackerelite.base:caught.warning.subject", "org.hackerelite.base:caught.warning.body")
        host.change_codes()
    end
    if action & 4 ~= 0 then
        if player then
            local tens = size < 0 and -((-size) // 10) or size // 10
            local amount = (((tens + 1) * 1000 + 0x80000000) & 0xffffffff) - 0x80000000
            local due = ((now + 10080 * 60) // 86400) * 86400
            host.fine(amount, due, "org.hackerelite.base:caught.fine.offence")
        end
        host.change_codes()
    end
    return "prepared"
end
local function disconnect(action)
    if action & 1 ~= 0 and host.target_matches() then host.disconnect() end
    return nil
end
return {respond=respond, disconnect=disconnect}
