-- SPDX-License-Identifier: GPL-3.0-or-later

local function place(size, available)
    return size <= available
end

return { place = place }
