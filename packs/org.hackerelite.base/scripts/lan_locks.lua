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
return {apply = apply}
