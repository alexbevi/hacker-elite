-- SPDX-License-Identifier: GPL-3.0-or-later
local function required(stage)
    return stage == "system" and 70 or 100
end

local function advance(stage, required_work, completed, units, version, target)
    local next_work = math.min(completed + units, required_work)
    if stage == "system" then
        if host.node_value(target, "visibility") < 2 and next_work == required_work then host.reveal(target, 2) end
        return next_work
    end
    if not host.target_accessible() then return next_work end
    local threshold = (next_work * 1024) // required_work
    for i = 0, host.link_count() - 1 do
        local from, to = host.link_value(i, "from"), host.link_value(i, "to")
        local visibility = host.link_value(i, "visibility")
        if (from == target or to == target) and visibility < 3 and host.link_value(i, "threshold") <= threshold then
            local full = version >= host.link_value(i, "difficulty")
            host.reveal_link(i, full and 3 or math.max(visibility, from == target and 1 or 2))
            local far = from == target and to or from
            if full and host.node_value(far, "visibility") == 0 then host.reveal(far, 1) end
        end
    end
    return next_work
end

return {required = required, advance = advance}
