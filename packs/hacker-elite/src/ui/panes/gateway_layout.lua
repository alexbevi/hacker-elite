-- SPDX-License-Identifier: GPL-3.0-or-later
local gateway = (...).gateway
local inspection = (...).inspection
local value = gateway.value
local key = "hacker-elite:gateway.layout."

local function tooltip(kind, index, filled)
  if not filled then return key .. "empty." .. kind end
  if kind == "cpu" then
    host.integer_arg("speed", host.cpu(index))
  elseif kind == "security" then
    host.string_arg("label", host.equipment("devices", index))
  elseif kind == "modem" then
    host.integer_arg("bandwidth", gateway.bandwidth())
  else
    return key .. kind
  end
  return host.format(key .. kind)
end

local function slots(x, y, kind, width, height, installed)
  local single = kind == "modem" or kind == "power"
  local count = single and 1 or value(kind .. "_slots")
  local image = "gateway/" .. kind .. ".tif"
  for i = 1, count do
    local id = "gateway_" .. kind
    if not single then id = id .. " " .. (i - 1) end
    local filled = i <= installed
    local left = x + host.slot(kind, i, "x")
    local top = y + host.slot(kind, i, "y")
    host.sprite(id, filled and image or "", left, top, width, height, 85, true)
    host.tooltip(tooltip(kind, i, filled))
    if filled then host.paint_box("active-outline", 0xffffff) end
  end
end

local function compose()
  local width = host.scaled(600, 640, 1024)
  local height = host.scaled(350, 480, 768)
  host.close_sound("close.wav", 25)
  host.fill("gateway_background", "Background", 20, 50, width, height, "", "")
  host.paint_box("outline", 0xffffff)
  host.image("gateway_close", "close.tif", "close_h.tif", "close_c.tif", width + 5, 52, 13, 13, 85, "close", "")
  host.text("gateway_title", key .. "title", "overlay-title", 25, 55, width - 15, 30, "", "")
  host.hit_box(25, 55, 100, 30)

  local w, h = value("width"), value("height")
  local x, y = 20 + width // 2 - w // 2, 50 + height // 2 - h // 2
  host.sprite("gateway_picture", "@diagram", x, y, w, h, 85, false)
  slots(x, y, "cpu", 32, 32, value("cpu_count"))
  slots(x, y, "memory", 10, 25, value("memory") // 8)
  slots(x, y, "security", 32, 32, value("devices_count"))
  slots(x, y, "modem", 50, 20, 1)
  slots(x, y, "power", 40, 30, 1)
  return "form"
end

return { open = inspection.open, compose = compose, handle = inspection.handle }
