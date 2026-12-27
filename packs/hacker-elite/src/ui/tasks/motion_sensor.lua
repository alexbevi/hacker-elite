-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.sensor."
local palette = {0x333333, 0xe6e633, 0xff4d4d}
local tooltips = {"clear", "one", "several", "many"}

local function open()
  return "sensor"
end

local function compose(_, instance)
  host.region("motionsensor_main " .. instance, 280, 20, 40, 5, "cancel", "")
  host.paint_box("active-outline", 0xffffff)
  return "window"
end

local function handle(state, phase, proximity)
  if phase == "cancel" then
    host.command("close", "")
    return state
  end
  local level = math.max(0, math.min(3, proximity))
  local tooltip = phase == "initial" and "tooltip" or tooltips[level + 1]
  host.appearance(palette[math.min(level, 2) + 1], key .. tooltip)
  return state
end

return {open = open, compose = compose, handle = handle}
