-- SPDX-License-Identifier: GPL-3.0-or-later

local function scroll_delta(position, extent, edge)
  local offset = math.modf(position - extent * 0.5)
  if offset > edge then
    return (offset - edge) / 3500
  end
  if offset < -edge then
    return (offset + edge) / 3500
  end
  return 0.0
end

local function select(x, y, width, height, elapsed)
  if elapsed > 20 and x >= 0 and x <= width and y >= 0 and y <= height then
    -- The stored native 0.42 lies just below 21/50, while 0.4 lies above 2/5.
    local edge_x = (21 * width - 1) // 50
    local edge_y = (2 * height) // 5
    host.scroll(scroll_delta(x, width, edge_x), scroll_delta(y, height, edge_y))
  end
  return nil
end

return { select = select }
