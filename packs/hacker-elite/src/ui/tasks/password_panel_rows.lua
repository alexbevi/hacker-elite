-- SPDX-License-Identifier: GPL-3.0-or-later

local function place(count, x, baseline, label_width, columns, step_x, step_y, glyph_width)
  host.label_cell(x, baseline, label_width)
  for index = 0, count - 1 do
    host.glyph_cell(x + index % columns * step_x, baseline + index // columns * step_y, glyph_width)
  end
end

return {place = place}
