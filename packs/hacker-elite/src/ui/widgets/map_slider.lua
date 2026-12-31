-- SPDX-License-Identifier: GPL-3.0-or-later

local function binary32(value)
  return (string.unpack("f", string.pack("f", value)))
end

local function paint(x, width, height, zoom, min_zoom, max_zoom)
  if height > 5 then
    for step = 0, 4 do
      local left = (step * width + 4) // 5
      local right = ((step + 1) * width + 4) // 5
      host.rect(left, 5, right - left, math.min(height - 5, step + 1), 0x518ad7)
    end
  end
  local offset = binary32((zoom - min_zoom) * (width - 4) / (max_zoom - min_zoom) + 2)
  local left = binary32(binary32(x + offset) - 1)
  local indicator = math.floor(binary32(left + 0.5)) - x
  host.rect(indicator, 0, 2, height, 0x0000b2)
  return nil
end

return { paint = paint }
