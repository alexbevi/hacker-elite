-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(state, height, upgrade)
  local y = height - 30
  local action = upgrade and "inspect" or "shortcut"
  host.image(action, "hud/memory.tif", "hud/memory_h.tif", "hud/memory_c.tif",
    upgrade and 340 or 300, y, 24, 24, 85, action, "")
  host.toggle_when(upgrade and "connection-analysis" or "finance")
  host.slide(200, y, 100)
  return "form"
end

local function handle(state, action, upgraded, selected)
  if action == "shortcut" and selected ~= "finance" then
    host.command("navigate", "finance")
  elseif action == "inspect" or action == "shortcut" then
    host.command("navigate", "connection-analysis")
  end
  return state
end

return { open = function() return "compact" end, compose = compose, handle = handle }
