-- SPDX-License-Identifier: GPL-3.0-or-later

local function visible(left, top, right, bottom, margin_x, margin_y)
  return left >= margin_x and right >= margin_x and top >= margin_y and bottom >= margin_y
end

return { visible = visible }
