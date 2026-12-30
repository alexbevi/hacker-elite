-- SPDX-License-Identifier: GPL-3.0-or-later

local imports = ...
local panel = imports.progress_panel
local definitions = imports.progress_panel_definitions
local tool = definitions.get(definitions.select("decypher"))
local catalog = "hacker-elite:" .. tool.kind .. ".ui."

local function compose(_, instance)
  local function control(role, x, y, w, h, action, tip)
    host.control(role, tool.controls .. "_" .. role .. " " .. instance,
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
  for _, phase in ipairs(tool.style.captions) do
    host.caption(phase, catalog .. "status." .. phase, tool.style.reveal)
  end
  return "window"
end

return {
  open = function() return "decypher" end,
  compose = compose,
  handle = function(state) return state end,
}
