-- SPDX-License-Identifier: GPL-3.0-or-later

local function binary32(value)
  return (string.unpack("f", string.pack("f", value)))
end

local function clamp_color(value)
  return math.max(0.0, math.min(1.0, value))
end

local function progress_color(width, multiplier)
  local shade = binary32(width / 100) * multiplier
  return 0.0, clamp_color(binary32(1.5 - shade)), clamp_color(shade), 0.6
end

local function declare()
  for width = 0, 150 do
    local red, green, blue, alpha = progress_color(width, 1)
    host.progress_fill(width, red, green, blue, alpha, progress_color(width, 2))
  end
end

return {declare = declare}
