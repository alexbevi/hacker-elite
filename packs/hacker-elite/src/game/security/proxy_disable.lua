-- SPDX-License-Identifier: GPL-3.0-or-later
local function required(stage, count)
    return count * (stage == "analyze" and 50 or 100)
end

local function advance(stage, required_work, completed, units, version)
    -- Tick advances once per admitted visible call, regardless of CPU units.
    local next = completed + 1
    if next < required_work then host.publish(next, "progress", false); return nil end
    local count = host.system_count()
    if stage == "analyze" then
        local trace = false
        for i = 0, count - 1 do
            if host.system_type(i) == 4 and host.system_enabled(i) and not host.system_bypassed(i) then trace = true end
        end
        host.publish(next, "ready", trace)
    else
        local failed = false
        for i = 0, count - 1 do
            if host.system_type(i) == 1 and host.system_enabled(i) and not host.system_bypassed(i) then
                if host.system_level(i) <= version then host.disable(i) else failed = true end
            end
        end
        host.publish(next, failed and "failed" or "succeeded", false)
    end
    return nil
end
return {required=required, advance=advance}
