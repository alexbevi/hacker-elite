-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(state, height, part)
  if part == "lan-view" then
    host.text("inspect_lan", "hacker-elite:public-service.lan-router.view.toggle", "button",
      370, height - 30, 40, 24, "inspect-lan", "")
    return "form"
  end
  if part == "lab-status" then
    host.image("lab_status", "hud/status.tif", "hud/status_h.tif", "hud/status_c.tif",
      260, height - 30, 24, 24, 85, "lab-status", "")
    host.toggle_when("hacker-elite:status-pane")
    return "form"
  end
  local upgrade = part == "connection-analysis"
  local y = height - 30
  local action = upgrade and "inspect" or "shortcut"
  host.image(action, "hud/memory.tif", "hud/memory_h.tif", "hud/memory_c.tif",
    upgrade and 340 or 300, y, 24, 24, 85, action, "")
  host.toggle_when(upgrade and "hacker-elite:connection-analysis" or "hacker-elite:finance-pane")
  host.slide(200, y, 100)
  return "form"
end

local function handle(state, action, upgraded, selected, lan_view)
  if action == "inspect-lan" then
    if not lan_view then return "" end
    host.command("toggle-lan", "")
  elseif action == "lab-status" then
    host.command("navigate", selected == "hacker-elite:status-pane" and "none" or "hacker-elite:status-pane")
  elseif action == "shortcut" and selected ~= "hacker-elite:finance-pane" then
    host.command("navigate", "hacker-elite:finance-pane")
  elseif action == "inspect" or action == "shortcut" then
    host.command("navigate", "hacker-elite:connection-analysis")
  end
  return state
end

return { open = function() return "compact" end, compose = compose, handle = handle }
