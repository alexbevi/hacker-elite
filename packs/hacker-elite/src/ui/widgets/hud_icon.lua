-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:hud."

local function icon(id, path, x, y, size, action, tip)
  host.image(id, path .. ".tif", path .. "_h.tif", path .. "_c.tif",
    x, y, size, size, 85, action, key .. tip .. ".tooltip")
end

return { draw = icon }
