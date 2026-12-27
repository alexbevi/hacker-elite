-- SPDX-License-Identifier: GPL-3.0-or-later

local panel = (...).progress_panel
local catalog = "hacker-elite:decypher.ui."

local function compose(_, instance)
  local function control(role, x, y, w, h, action, tip)
    host.control(role, "decypher_" .. role .. " " .. instance,
      x, y, w, h, action, tip and catalog .. tip or "")
  end

  control("title", 265, 450, 20, 15, "hover", "icon.tooltip")
  control("border", 285, 450, 120, 15, "primary")
  control("progress", 285, 450, 120, 13, "primary", "progress.tooltip")
  control("close", 405, 450, 13, 13, "close", "close.tooltip")
  host.motion_adjustment("progress", 0, 1)
  host.motion_adjustment("close", 0, 1)
  panel.art("software/dec.tif")
  host.caption("title", catalog .. "status.target", 0)
  host.caption("working", catalog .. "status.working", 50)
  return "window"
end

return {
  open = function() return "decypher" end,
  compose = compose,
  handle = function(state) return state end,
}
