-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
  host.shape("endpoint", "button", 300, 40, 100, 18, "", "")
  host.bind_caption("location")
  host.shape("clock", "button", 20, 3, 147, 15, "", "")
  host.bind_caption("date")
  host.shape("hold", "button", 297, 3, 15, 15, "hold", "")
  host.shape("invalid", "button", 440, 40, 24, 18, "invalid", "")
  host.shape("quiet", "button", 470, 40, 24, 18, "quiet", "")
  host.shape("run", "button", 500, 40, 24, 18, "run", "")
  host.refresh_fields(0, false, true)
  host.refresh_fields(4, true, false)
  host.dialog("hacker-elite:hud.pause.title", "hacker-elite:hud.pause.body", "continue")
  host.action_error("hacker-elite:ui.action.unavailable.title", "hacker-elite:desktop.clock.failed")
  return "form"
end

local function handle(state, action, responding)
  if responding and action == "continue" then
    host.command("speed", "4")
  elseif action == "hold" then
    host.command("pause", "")
  elseif action == "quiet" then
    host.command("pause", "silent")
  elseif action == "run" then
    host.command("speed", "4")
  elseif action == "invalid" then
    host.command("speed", "5")
  end
  return state
end

return { open = function() return "compact" end, compose = compose, handle = handle }
