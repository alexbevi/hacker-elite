-- SPDX-License-Identifier: GPL-3.0-or-later
local function required()
    return 300
end

local function advance(required_work, completed, units, version)
    local next_work = math.min(completed + units, required_work)
    local threshold = (next_work * 1024) // required_work
    for i = 0, host.node_count() - 1 do
        local visibility = host.node_value(i, "visibility")
        if visibility < 2 and host.node_value(i, "threshold") <= threshold then
            local tier = math.modf(version - 1 - host.node_value(i, "difficulty"))
            if tier == 0 or tier == 1 then host.reveal(i, math.max(visibility, tier + 1)) end
        end
    end
    return next_work
end

return {required = required, advance = advance}
