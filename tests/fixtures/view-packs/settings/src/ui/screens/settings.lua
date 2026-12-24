-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "compact"
end

local function compose(state, address, initial, count, selected, changed, resolution, font, animation, music)
  local label = "hacker-elite:options." .. (music and "on" or "off")
  host.text("speaker", label, "button", 80, 60, 100, 20, "switch", "")
  assert(font ~= 0, "Rejected after registering a control")
  host.text("bad-index", label, "button", 80, 90, 100, 20, "invalid", "")
  host.text("bad-layout", label, "button", 80, 120, 100, 20, "small", "")
  return "form"
end

local function handle(state, action, resolution, font, animation, music)
  if action == "switch" then host.command("music-enabled", tostring(not music)) end
  if action == "invalid" then host.command("resolution", "999") end
  if action == "small" then host.command("font-size", "0") end
  if action == "escape" then host.command("cancel", "") end
  if action == "return" then host.command("apply", "") end
  return state
end

return { open = open, handle = handle, compose = compose }
