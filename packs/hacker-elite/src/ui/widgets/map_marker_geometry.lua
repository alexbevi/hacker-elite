-- SPDX-License-Identifier: GPL-3.0-or-later

local function compose()
  local width, height = 7, 7
  host.hit_bounds(-(width // 2), -(height // 2), width, height)
  host.fill(0, 0, width, height)
  host.hover_margin(2, 2)
  return nil
end

return { compose = compose }
