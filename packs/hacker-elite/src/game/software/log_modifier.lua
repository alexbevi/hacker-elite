-- SPDX-License-Identifier: GPL-3.0-or-later
local function target(phase, visible)
    return visible and (phase == "target" or phase == "editing")
end

local function commit(version, log_type)
    return 50
end

local function advance(remaining, units, present, connected)
    if units == 0 then return "idle" end
    if not present then return "lost-slot" end
    if not connected then return "disconnected" end
    if units < remaining then return "working" end
    return "apply"
end

local function retire(units)
    return true
end

return {target=target, commit=commit, advance=advance, retire=retire}
