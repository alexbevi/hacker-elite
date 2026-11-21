-- SPDX-License-Identifier: GPL-3.0-or-later
local function apply(enable)
    local path_affected = false
    for slot = 0, 2 do
        if host.present(slot) then
            host.set(slot, enable and slot == 2 and "auxiliary" or "enabled", enable)
            if enable and host.on_path(slot) then path_affected = true end
        end
    end
    return path_affected
end

local function isolate(enable)
    if host.present(0) then host.set(0, "enabled", enable) end
    if host.present(1) then host.set(1, "enabled", not enable) end
    return host.on_path(enable and 0 or 1)
end

return {apply = apply, isolate = isolate}
