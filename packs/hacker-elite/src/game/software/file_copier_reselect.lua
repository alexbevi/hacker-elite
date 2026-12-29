-- SPDX-License-Identifier: GPL-3.0-or-later

local function pickup(phase, _)
    return phase == 0 or phase == 2
end

local function select_pickup(phase, action, visible, eligible)
    return visible and eligible and action ~= "retire" and pickup(phase, action)
end

return { pickup = pickup, select_pickup = select_pickup }
