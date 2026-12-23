-- SPDX-License-Identifier: GPL-3.0-or-later
local function draw_row(address, row, index, offset, duration)
  local suffix = string.format(" %d %d %s", row.index or index, row.page, address) .. (row.suffix or "")
  local enabled = row.action ~= ""
  local normal = "menuscreenoption.tif"
  local opacity = row.opacity or (enabled and 85 or 50)
  host.image("menuscreenimage" .. suffix, normal, enabled and "menuscreenoption_h.tif" or normal,
    enabled and "menuscreenoption_c.tif" or normal, 100, 130 + offset, 16, 16, opacity, row.action, row.tip)
  host.slide(-350, 120 + offset, duration)
  host.text("menuscreentext" .. suffix, row.label, enabled and "option" or "dimmed-option",
    140, 125 + offset, 300, 32, row.action, row.tip)
  host.slide(-300, 115 + offset, duration)
end

local function draw(address, title, subtitle, rows)
  assert(#rows > 0, "A menu requires at least one option")
  host.text("menuscreen_maintitle", title, "title", 80, 60, 350, 25, "", "")
  host.text("menuscreen_subtitle", subtitle, "subtitle", 80, 80, 350, 20, "", "")

  local pitch = math.min(30, (768 - 125 - 32) // math.max(1, #rows - 1))
  local interval = 1000 // #rows
  for i, row in ipairs(rows) do
    draw_row(address, row, i - 1, (i - 1) * pitch, i * interval)
  end
end

return { draw = draw }
