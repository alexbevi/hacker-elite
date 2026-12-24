-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(state, width, height)
  local function strip(kind, hover, reflow)
    host.image(kind .. "-", "hud/email_c.tif", "hud/email.tif", "hud/email_h.tif",
      40, height - 60, 24, 24, 100, kind, "hacker-elite:hud.notification.message.tooltip")
    host.flow(80, 25, 200, reflow, hover)
  end
  strip("mission", "", 0)
  host.sound("click.wav", 50)
  strip("message", "hacker-elite:hud.notification.message.hover", 100)
  return "form"
end

local function handle(state, action, selected)
  if action == "mission" then host.command("open", "") end
  return state
end

return { open = function() return "inbox" end, compose = compose, handle = handle }
