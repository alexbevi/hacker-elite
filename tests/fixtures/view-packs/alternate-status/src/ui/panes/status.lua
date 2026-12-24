-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "alternate"
end

local function compose()
  host.close_sound("close.wav", 40)
  host.text("inspect", "hacker-elite:desktop.status.none", "button", 740, 205, 120, 20, "inspect", "")
  assert(host.number(0, "uplink") ~= 2, "Rejected proposed rating")
  host.text("dismiss", "hacker-elite:desktop.status.title", "button", 740, 265, 120, 20, "dismiss", "")
  return "form"
end

local function handle(state, action)
  if action == "dismiss" then host.command("close", "") end
  return state
end

return { open = open, compose = compose, handle = handle }
