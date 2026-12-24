-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.connection-analysis."

local function open()
  return "waiting"
end

local function compose(phase, initial, _, connected, _, available, count)
  if initial then
    host.capacity(5)
    host.close_sound("close.wav", 45)
    host.text("compact_close", key .. "title", "button", 740, 233, 190, 20, "back", "")
    host.icon_set("device", "analyser/unknown.tif", "", "", "Background")
    host.node("first", "ignore")
    host.node("second", "choose")
    host.node("missing", "choose")
  end
  if connected and available and count > 0 then
    host.place("missing", "device", 860, 260, 32, 32, count + 1)
    host.place("first", "device", 740, 260, 32, 32, 1)
    if phase == "waiting" then
      host.after(250, "ready")
    else
      host.place("second", "device", 800, 260, 32, 32, 1)
    end
  end
  return "diagram"
end

local function handle(state, action)
  if action == "back" then host.command("close", "")
  elseif action == "choose" then host.command("target", "")
  else return "" end
  return state
end

return { open = open, compose = compose, handle = handle }
