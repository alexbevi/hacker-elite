-- SPDX-License-Identifier: GPL-3.0-or-later
local icon = (...).hud_icon.draw

local function compose(state, width, height)
  local function strip(kind, image, reflow, hover)
    icon("hud_" .. kind .. " ", "hud/" .. image, 222, height - 41, 24, kind, "notification." .. kind)
    host.flow(width - 30, -30, 1000, reflow, hover)
    host.sound("newmail.wav", 25)
  end
  strip("message", "email", 0, "hacker-elite:hud.notification.message.hover")
  strip("mission", "mission", 300, "description")
  return "form"
end

local function handle(state, action, selected)
  if action ~= "message" and action ~= "mission" then return "" end
  host.command(selected and "close" or "open", "")
  return state
end

return { open = function() return "notifications" end, compose = compose, handle = handle }
