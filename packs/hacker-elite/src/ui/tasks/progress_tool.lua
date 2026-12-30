-- SPDX-License-Identifier: GPL-3.0-or-later

local imports = ...
local panel = imports.progress_panel
local definitions = imports.progress_panel_definitions

local function compose(_, instance, program)
  local tool = definitions.get(program)
  local key = "hacker-elite:" .. tool.kind .. ".ui."
  local function control(role, x, y, w, h, action, tooltip)
    host.control(role, tool.controls .. "_" .. role .. " " .. instance,
      x, y, w, h, action or "", tooltip and key .. tooltip or "")
  end

  local node = tool.node
  local y = node and 450 or 422
  control("title", 265, y, 20, 15, not node and "primary", "go.tooltip")
  control("border", 285, y, 120, 15, node and "primary")
  control("progress", 285, y + 1, 0, 13, node and "primary", "progress.tooltip")
  control("close", 405, y + 1, 13, 13, "close", "close.tooltip")
  panel.art(node and "software/lan.tif" or "software/go.tif")

  host.caption("title", key .. "title", 0)
  for _, phase in ipairs(tool.style.captions) do
    host.caption(phase, key .. "status." .. phase, tool.style.reveal)
  end
  return "window"
end

return {
  open = function() return "progress" end,
  compose = compose,
  handle = function(state) return state end,
}
