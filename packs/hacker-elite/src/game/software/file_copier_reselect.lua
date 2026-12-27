-- SPDX-License-Identifier: GPL-3.0-or-later

local function pickup(phase, _)
    return phase == 0 or phase == 2
end

return { pickup = pickup }
