-- SPDX-License-Identifier: GPL-3.0-or-later
-- Native phases and numeric stores: docs/evidence/file-copier.md.
local integer, number = host.ext_integer, host.ext_number
local divide, multiply = host.ext_div, host.ext_mul
local function evaluate(event, phase, required, completed)
    local action = "none"
    if event == "target" then
        if phase == 0 and host.target_kind() == "bank" and host.target_available() then
            local size = host.ext_store_float(integer(host.target_size()))
            local bandwidth = math.min(host.modem(), host.bandwidth_limit())
            required = host.ext_truncate(multiply(divide(number(size), integer(bandwidth)), integer(45)))
            required = math.max(1, required // 2)
            completed, action = 0, "bind-source"
        elseif phase == 2 then
            if not host.source_available() then action = "retire"
            elseif host.target_kind() == "bank" and host.placement_free() then phase, action = 3, "store"
            elseif host.target_kind() == "message" then phase, action = 3, "attach" end
        end
    elseif event == "tick" then
        if host.visible() then
            if phase == 0 then
                if host.source_bound() then phase = 1 end
            elseif phase == 1 then
                if (host.source_remote() and not host.connected()) or not host.source_available() then action = "retire"
                elseif host.units() > 0 then
                    completed = math.min(math.max(1, required), completed + host.units())
                    if completed >= required then phase = 2 end
                end
            elseif phase == 2 then
                if host.source_remote() and not host.connected() then action = "retire" end
            elseif phase == 3 then phase, required, completed, action = 0, 0, 0, "clear-source" end
        end
    else error("Unknown File Copier event") end
    host.publish(phase, required, completed, action)
    return nil
end
return {evaluate=evaluate}
