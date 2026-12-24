-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "alternate"
end

local function compose()
  host.close_sound("close.wav", 40)
  host.text("inspect", "hacker-elite:gateway.layout.title", "button", 280, 220, 170, 20, "close", "")
  local x = host.slot("cpu", 1, "x")
  local y = host.slot("cpu", 1, "y")
  host.sprite("custom_slot", "gateway/power.tif", 280 + x, 260 + y, 40, 30, 100, true)
  host.tooltip("hacker-elite:gateway.layout.power")
  host.text("dismiss", "hacker-elite:desktop.hardware.layout", "button", 280, 320, 170, 20, "return", "")
  return "form"
end

local function handle(state, action)
  if action ~= "return" then return "" end
  host.command("close", "")
  return state
end

return { open = open, compose = compose, handle = handle }
