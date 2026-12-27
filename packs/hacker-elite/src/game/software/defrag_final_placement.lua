-- SPDX-License-Identifier: GPL-3.0-or-later

local function choose(size, count)
    for index = 1, count do
        if host.free_size(index) >= size then return index end
    end
    return 0
end

return { choose = choose }
