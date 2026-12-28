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

local function compose()
  host.border("normal", 0.2, 0.2, 0.4, 0.3, 0.3, 0.5)
  host.border("hover", 0.2, 0.2, 0.5, 0.5, 0.5, 0.6)
  host.border("pressed", 0.5, 0.5, 0.6, 0.7, 0.7, 0.6)
  host.border_outline(0.3, 0.3, 0.7)
  for width = 0, 150 do
    local red, green, blue, alpha = progress_color(width, 1)
    host.progress_fill(width, red, green, blue, alpha, progress_color(width, 2))
  end
  return "palette"
end

local function empty()
    return ""
end

return {open = empty, handle = empty, compose = compose}
