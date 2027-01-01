-- SPDX-License-Identifier: GPL-3.0-or-later

local key = "hacker-elite:gateway.devices.ui.sensor."
local palette = {0x204060, 0x80a0c0, 0x4080c0}

local function open()
  return "indicator"
end

local function compose(_, instance)
  host.region("motionsensor_main " .. instance, 277, 35, 43, 7, "dismiss-indicator", "")
  host.paint_box("active-outline", 0xd2e6fa)
  return "window"
end

local function handle(state, phase, proximity)
  if phase == "dismiss-indicator" then
    host.command("close", "")
  elseif phase == "initial" then
    host.appearance(palette[1], key .. "tooltip")
  elseif proximity <= 0 then
    host.appearance(palette[1], key .. "clear")
  elseif proximity == 1 then
    host.appearance(palette[2], key .. "one")
  else
    host.appearance(palette[3], "sensor-view:busy")
  end
  return state
end

return {open = open, compose = compose, handle = handle}
