-- SPDX-License-Identifier: GPL-3.0-or-later
local function required(stage, count)
    return count * (stage == "analyze" and 40 or 80)
end

local function advance(stage, required_work, completed, units, version)
    local next = completed + 1
    if next < required_work then host.publish(next, "progress", false); return nil end
    local count, monitor = host.system_count(), false
    for i = 0, count - 1 do
        if host.system_type(i) == 4 and host.system_enabled(i) and not host.system_bypassed(i) then monitor = true end
    end
    if stage == "analyze" then
        host.publish(next, "ready", monitor)
    else
        local failed, disabled = false, false
        for i = 0, count - 1 do
            if host.system_type(i) == 2 and host.system_enabled(i) and not host.system_bypassed(i) then
                if host.system_level(i) <= version then host.disable(i); disabled = true else failed = true end
            end
        end
        host.publish(next, failed and "failed" or "succeeded", disabled and monitor)
    end
    return nil
end
return {required=required, advance=advance}
