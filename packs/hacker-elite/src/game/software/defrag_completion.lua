-- SPDX-License-Identifier: GPL-3.0-or-later

local function finished(completed, required)
    return completed == required
end

local function settle()
    return "publish"
end

return {finished = finished, settle = settle}
