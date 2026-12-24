-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "custom"
end

local function handle(state, action)
  if action == "leave" then
    host.command("menu", "")
  else
    host.play("zap.wav", 10)
    host.expand_outline(322, 260, 54, 38, 80, 80, 0xff9900, 600)
    if action == "fail" then error("Cancelled signal") end
  end
  return state
end

local function compose()
  host.region("custom-backdrop", 0, 0, 1024, 768, "", "")
  local label = "hacker-elite:public-service.protovision.simulation.close"
  host.text("custom-node", label, "button", 230, 242, 184, 36, "pulse", "")
  host.text("cancelled", label, "button", 230, 340, 184, 36, "fail", "")
  host.text("wrong-route", label, "button", 230, 420, 184, 36, "leave", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
