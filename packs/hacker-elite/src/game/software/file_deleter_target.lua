-- SPDX-License-Identifier: GPL-3.0-or-later

local function accept(phase, size, _)
    return phase == "target" and size >= 0
end

return { accept = accept }
