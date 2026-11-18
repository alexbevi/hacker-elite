-- SPDX-License-Identifier: GPL-3.0-or-later
return {schedule=function(now, amount, player)
    local terminal = now + 180 * 60
    local event
    if player then
        event = host.seizure(terminal, amount, "org.hackerelite.base:missions.fine-failure.player.reason")
    else
        local years = amount < 0 and -((-amount) // 1000) or amount // 1000
        event = host.arrest(terminal, amount, years, "org.hackerelite.base:missions.fine-failure.person.reason")
    end
    host.warning(event, now + 178 * 60)
    host.schedule(event)
    return nil
end}
