-- SPDX-License-Identifier: GPL-3.0-or-later

local function classify(name)
    return name == "PLAYER"
end

return { classify = classify }
