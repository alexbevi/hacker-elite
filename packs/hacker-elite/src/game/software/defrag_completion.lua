-- SPDX-License-Identifier: GPL-3.0-or-later

local function finished(completed, required)
    return completed == required
end

return { finished = finished }
