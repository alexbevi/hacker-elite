-- SPDX-License-Identifier: GPL-3.0-or-later

local function tick(phase, bound, available, remote, connected)
    if phase == "target" then
        if bound then return "start" end
        host.pickup()
    elseif phase == "finished" then
        host.pickup()
        return "reset"
    elseif phase == "deleting" then
        if not available or (remote and not connected) then return "retire" end
        if host.advance() then
            host.pickup()
            return "erase"
        end
    else
        error("Invalid File Deleter phase")
    end
    return "hold"
end

return { tick = tick }
