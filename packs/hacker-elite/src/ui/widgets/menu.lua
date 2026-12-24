-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = {title = "menuscreen_maintitle", subtitle = "menuscreen_subtitle"}

function remote.row(address, row, index)
  local suffix = string.format(" %d %d %s", row.index or index, row.page, address) .. (row.suffix or "")
  return "menuscreenimage" .. suffix, "menuscreentext" .. suffix
end

local function draw_row(icon, text, row, offset, duration)
  local enabled = row.action ~= ""
  local normal = "menuscreenoption.tif"
  local opacity = row.opacity or (enabled and 85 or 50)
  host.image(icon, normal, enabled and "menuscreenoption_h.tif" or normal,
    enabled and "menuscreenoption_c.tif" or normal, 100, 130 + offset, 16, 16, opacity, row.action, row.tip)
  host.slide(-350, 120 + offset, duration)
  host.text(text, row.label, enabled and "option" or "dimmed-option",
    140, 125 + offset, 300, 32, row.action, row.tip)
  host.slide(-300, 115 + offset, duration)
end

local function heading(title, subtitle, controls)
  controls = controls or remote
  host.text(controls.title, title, "title", 80, 60, 350, 25, "", "")
  host.text(controls.subtitle, subtitle, "subtitle", 80, 80, 350, 20, "", "")
end

local function draw(address, title, subtitle, rows, controls)
  controls = controls or remote
  assert(#rows > 0, "A menu requires at least one option")
  heading(title, subtitle, controls)

  local pitch = math.min(30, (768 - 125 - 32) // math.max(1, #rows - 1))
  local interval = 1000 // #rows
  for i, row in ipairs(rows) do
    local icon, text = controls.row(address, row, i - 1)
    draw_row(icon, text, row, (i - 1) * pitch, i * interval)
  end
end

return { draw = draw, heading = heading }
