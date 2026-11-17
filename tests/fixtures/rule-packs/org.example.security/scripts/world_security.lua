-- SPDX-License-Identifier: GPL-3.0-or-later
-- Practice rule: a fixed 90-second wait per hop, including the first.
local function idle(now, next_update)
    if now > next_update then return now + 2 end
    return next_update
end

local function describe(address)
    if address == "128.185.0.4" then
        host.computer(0, 90, 1)
        host.system(4, 1, true, false)
    else host.unavailable() end
    return nil
end
local function evaluate(event, now, name, active, cursor, deadline, monitor, index, scan_due, flagged, next_update)
    if event == "connect" then
        active, cursor, deadline, monitor, index, scan_due, flagged = false, 0, now + 90, 0, 0, 0, -1
    elseif event == "password-target" or event == "trace-request" or (event == "login" and name == "admin") then active = true
    elseif event == "disconnect" then active, cursor, monitor, flagged = false, 0, 0, -1
    elseif event == "end-trace" then active = false end
    local caught = false
    if event == "update" and now > next_update then
        if active and cursor < host.route_size() - 1 and now > deadline then
            cursor, deadline = cursor + 1, now + 90
        end
        caught = active and cursor == host.route_size() - 1
        next_update = idle(now, next_update)
    end
    host.publish(active, cursor, deadline, monitor, index, scan_due, flagged, next_update,
                 caught, active and (host.route_size() - cursor - 1) * 90 or 0)
    return nil
end
local function caught(action, recent, current, previous)
    if action == 0 or action == 1 then
        host.caught(recent + 2, current + 2, previous, action == 1 and "disconnect" or "none")
    else host.caught(recent, current, previous, "unsupported") end
    return nil
end
return {describe=describe, evaluate=evaluate, caught=caught, idle=idle,
        file_target_allowed=function() return true end, log_target_allowed=function() return false end}
