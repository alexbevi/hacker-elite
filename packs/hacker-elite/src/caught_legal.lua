-- SPDX-License-Identifier: GPL-3.0-or-later
local function schedule(action, now, player)
    local reason = player and "org.hackerelite.base:caught.legal.player.reason"
                          or "org.hackerelite.base:caught.legal.person.reason"
    if (action & 8) ~= 0 then
        local event = host.event(player and "gateway-seizure" or "arrest", now + 180 * 60, reason)
        host.warning(event, now + 178 * 60)
        host.schedule(event)
    end
    if (action & 16) ~= 0 then
        local event = host.event(player and "gateway-seizure" or "shot-by-feds", now + 5 * 60, reason)
        host.warning(event, now + 4 * 60)
        host.schedule(event)
    end
    return nil
end
return {schedule=schedule}
