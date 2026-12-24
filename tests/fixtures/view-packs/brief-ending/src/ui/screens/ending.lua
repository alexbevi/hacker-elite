-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose()
  host.text("notice", "hacker-elite:connection-lost.body", "center", 40, 40, 440, 40, "inspect", "")
  host.hover_border()
  host.reveal_after(75, 1, 100)
  local icon = "mainmenu/pi.tif"
  host.image("leave", icon, icon, icon, 892, 736, 16, 16, 100, "leave", "")
  host.show_after(125, 1)
  return "form"
end

local function handle(state, action)
  if action ~= "leave" then return "" end
  host.command("open", "login")
  return state
end

return { open = function() return "brief" end, compose = compose, handle = handle }
