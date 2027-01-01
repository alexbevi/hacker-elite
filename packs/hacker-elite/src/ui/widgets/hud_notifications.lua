-- SPDX-License-Identifier: GPL-3.0-or-later
local icon = (...).hud_icon.draw
local tooltip = (...).hud_notification_tooltip.compose
local hover = {
  message = "hacker-elite:hud.notification.message.hover",
  mission = "description",
}

local function compose(state, width, height, kind)
  if kind then return tooltip(kind, hover[kind] or hover.message) end

  local function strip(kind, image, reflow, offset_list)
    icon("hud_" .. kind .. " ", "hud/" .. image, 222, height - 41, 24, kind, "notification." .. kind)
    host.flow_from(width - 30, -30, 1000, reflow, "script", offset_list)
    host.sound("newmail.wav", 25)
  end
  strip("message", "email", 0, "")
  strip("mission", "mission", 300, "message")
  host.action_error("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  return "form"
end

local function handle(state, action, selected)
  if action ~= "message" and action ~= "mission" then return "" end
  if selected then
    host.command("close", "close")
  else
    host.command("open", action)
  end
  return state
end

return { open = function() return "notifications" end, compose = compose, handle = handle }
