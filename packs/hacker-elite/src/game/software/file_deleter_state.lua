-- SPDX-License-Identifier: GPL-3.0-or-later

local function request_pickup()
    if host.pickup_eligible() then host.pickup() end
end

local function tick(phase, bound, available, remote, connected)
    if phase == "target" then
        if bound then return "start" end
        request_pickup()
    elseif phase == "finished" then
        request_pickup()
        return "reset"
    elseif phase == "deleting" then
        if not available or (remote and not connected) then return "retire" end
        if host.advance() then
            request_pickup()
            return "erase"
        end
    else
        error("Invalid File Deleter phase")
    end
    return "hold"
end

return { tick = tick }
