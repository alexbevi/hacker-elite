-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(phase, targeting, grid_active)
    if targeting then
        return phase == "idle" and "attach" or "confirm"
    end
    if phase == "idle" then return "hold" end
    if phase == "finished" or not grid_active then return "close" end
    return "update"
end

return { choose = choose }
