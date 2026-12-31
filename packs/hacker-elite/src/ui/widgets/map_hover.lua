-- SPDX-License-Identifier: GPL-3.0-or-later

local function place(x, y, _, _, panel_width, panel_height, map_x, map_y, map_width, map_height, dx, dy)
  host.place(
    math.min(math.max(0, x + dx), map_x + map_width - panel_width - 2),
    math.min(math.max(0, y + dy), map_y + map_height - panel_height - 2))
  return nil
end

return { place = place }
