-- SPDX-License-Identifier: GPL-3.0-or-later
local modules = ...
local icon = modules.hud_icon.draw
local calendar = modules.calendar
local key = "hacker-elite:hud."
local speeds = { "paused", "normal", "fast", "veryfast" }

local function label(field, x, width)
  host.shape("hud_" .. field, "button", x, 3, width, 15, "", key .. field .. ".tooltip")
end

local function compose()
  icon("hud_mainmenu", "close", 3, 4, 13, "logoff", "logoff")
  host.region("hud_topleftclick", 0, 0, 3, 3, "logoff", key .. "logoff.tooltip")
  label("date", 20, 147)
  host.date_caption(calendar.long, true)
  host.date_months(calendar.month_keys())
  label("location", 170, 90)
  host.location_caption(key .. "location.caption")
  for index, name in ipairs(speeds) do
    local speed = index - 1
    icon("hud_speed " .. speed, "hud/speed" .. speed, 263 + 17 * speed, 3, 15, name, "speed." .. name)
    host.pressed_when(speed)
  end
  for speed = 0, 4 do
    local running = speed ~= 0
    host.refresh_fields(speed, running, running)
  end
  host.dialog(key .. "pause.title", key .. "pause.body", "resume")
  host.action_error("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  return "form"
end

local function handle(state, action, responding)
  if responding then
    if action ~= "resume" then return "" end
    host.command("speed", "1")
  elseif action == "logoff" then
    host.command("logoff", "")
  elseif action == "paused" then
    host.command("pause", "dialog")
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
