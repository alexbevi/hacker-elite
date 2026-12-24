-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:hud."
local speeds = { "paused", "normal", "fast", "veryfast" }

local function icon(id, path, x, y, size, action, tip)
  host.image(id, path .. ".tif", path .. "_h.tif", path .. "_c.tif",
    x, y, size, size, 85, action, key .. tip .. ".tooltip")
end

local function label(field, x, width)
  host.shape("hud_" .. field, "button", x, 3, width, 15, "", key .. field .. ".tooltip")
  host.bind_caption(field)
end

local function compose()
  icon("hud_mainmenu", "close", 3, 4, 13, "logoff", "logoff")
  host.region("hud_topleftclick", 0, 0, 3, 3, "logoff", key .. "logoff.tooltip")
  label("date", 20, 147)
  label("location", 170, 90)
  for index, name in ipairs(speeds) do
    local speed = index - 1
    icon("hud_speed " .. speed, "hud/speed" .. speed, 263 + 17 * speed, 3, 15, name, "speed." .. name)
    host.pressed_when(speed)
  end
  host.dialog(key .. "pause.title", key .. "pause.body", "resume")
  return "form"
end

local function handle(state, action, responding)
  if responding then
    if action ~= "resume" then return "" end
    host.command("speed", "1")
  elseif action == "logoff" then
    host.command("logoff", "")
  elseif action == "paused" then
    host.command("pause", "")
  else
    for index, name in ipairs(speeds) do
      if name == action then
        host.command("speed", tostring(index - 1))
        return state
      end
    end
    return ""
  end
  return state
end

return { open = function() return "header" end, compose = compose, handle = handle }
