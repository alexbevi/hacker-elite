-- SPDX-License-Identifier: GPL-3.0-or-later

local function paint(first, last, start_color, end_color, border_color, ink)
  for i = first, last do
    local width, height = host.width(i), host.height(i)
    local legacy = host.legacy(i, 1) and host.legacy(i, 2)
    local first_baseline = legacy and 10 or 3 + host.baseline(i, 1)
    local second_baseline = legacy and 20 or 3 + host.row_height(i, 1) + host.baseline(i, 2)
    host.gradient(i, start_color, end_color)
    host.border(i, 0, 0, width + 1, height + 1, border_color)
    host.text(i, 1, 5, 0, width - 10, height, first_baseline, ink)
    host.text(i, 2, 5, 0, width - 10, height, second_baseline, ink)
  end
  return nil
end

return { paint = paint }
