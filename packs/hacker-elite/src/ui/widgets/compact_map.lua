-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:map."

local function compose(state, width, defcon)
  local w = width * 29 // 100
  local h = w * 100 // 188
  local x, y = width - w - 3, 3
  local image = defcon and "worldmapsmall_defcon.tif" or "worldmapsmall.tif"

  host.region("worldmap_smallmap", x, y, w, h, "expand", key .. "compact.tooltip")
  host.route_map(image, 100, 1, 0x518ad7, 0x6666cc)
  host.region("worldmap_connect", x, y + h + 1, w, 15, "disconnect", key .. "disconnect.tooltip")
  host.connected_button(key .. "disconnect.label")
  host.region("worldmap_toprightclick", width - 3, 0, 3, 3, "expand", key .. "compact.tooltip")
  return "form"
end

local function handle(state, action, connected)
  if action ~= "expand" and not (connected and action == "disconnect") then return "" end
  host.command(action, "")
  return state
end

return { open = function() return "compact" end, compose = compose, handle = handle }
