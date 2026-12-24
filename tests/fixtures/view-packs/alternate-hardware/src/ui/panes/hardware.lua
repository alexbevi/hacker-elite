-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "custom"
end

local function compose()
  host.close_sound("close.wav", 40)
  host.text("keep", "hacker-elite:desktop.hardware.title", "button", 735, 210, 170, 20, "close", "")
  if host.number(0, "memory") == 32 then host.cpu(0) end
  host.integer_arg("bandwidth", host.number(0, "modem"))
  local modem = host.format("hacker-elite:desktop.hardware.bandwidth")
  host.text("raw_modem", modem, "button", 735, 245, 250, 20, "show", "")
  host.text("leave", "hacker-elite:desktop.hardware.layout", "button", 735, 280, 170, 20, "leave", "")
  return "form"
end

local function handle(state, action)
  if action == "show" then host.command("layout", "")
  elseif action == "leave" then host.command("close", "")
  else return "" end
  return state
end

return { open = open, compose = compose, handle = handle }
