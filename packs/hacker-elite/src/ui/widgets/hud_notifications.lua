-- SPDX-License-Identifier: GPL-3.0-or-later
local icon = (...).hud_icon.draw

local function tooltip(kind)
  if kind == "mission" then return host.value("description") end
  host.string_arg("subject", host.value("subject"))
  host.string_arg("sender", host.value("sender"))
  return host.format("hacker-elite:hud.notification.message.hover")
end

local function compose(state, width, height, kind)
  if kind then return tooltip(kind) end

  local function strip(kind, image, reflow, offset_list)
    icon("hud_" .. kind .. " ", "hud/" .. image, 222, height - 41, 24, kind, "notification." .. kind)
    host.flow_from(width - 30, -30, 1000, reflow, "script", offset_list)
    host.sound("newmail.wav", 25)
  end
  strip("message", "email", 0, "")
  strip("mission", "mission", 300, "message")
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
