-- SPDX-License-Identifier: GPL-3.0-or-later
local function required(stage)
    return stage == "system" and 70 or 100
end

local function advance(stage, required_work, completed, units, version, target, current)
    local next_work = math.min(completed + units, required_work)
    if stage == "system" then
        if host.node_value(target, "visibility") < 2 and next_work == required_work then host.reveal(target, 2) end
        return next_work
    end
    if host.node_value(target, "locked") ~= 0 or host.node_value(target, "subnet_allowed") == 0 then
        return next_work
    end
    local accessible = target == current
    for i = 0, host.link_count() - 1 do
        local from, to = host.link_value(i, "from"), host.link_value(i, "to")
        local visibility = host.link_value(i, "visibility")
        if (from == target and (visibility & 1) ~= 0) or (to == target and visibility >= 2) then
            accessible = true
        end
    end
    if not accessible then return next_work end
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
