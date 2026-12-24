-- SPDX-License-Identifier: GPL-3.0-or-later
local pane = {}

function pane.frame(title, key, background, height)
  host.close_sound("close.wav", 25)
  host.shape(background or "localint_background", "panel", 725, 187, 296, height or 480, "", "")
  host.text(title, key .. "title", "button", 728, 190, 289, 15, "close", key .. "close.tooltip")
end

function pane.heading(id, key, x, y)
  host.text(id, key, "mini-title", x, y, 1024 - x, 20, "", "")
  host.hit_box(x, y, 80, 20)
end

function pane.caption(id, text, x, y, width, height, duration)
  host.text(id, text, "local-text", x, y, width, height, "", "")
  if duration then host.reveal(duration) else host.reveal_rate(50) end
end

function pane.open()
  return "snapshot"
end

function pane.handle(state, action)
  if action ~= "close" then return "" end
  host.command("close", "")
  return state
end

return pane
