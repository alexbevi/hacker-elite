-- SPDX-License-Identifier: GPL-3.0-or-later
local route = (...).route
local function compose(state, width, defcon)
  host.region("toggle", 20, 4, 188, 15, "zoom", "hacker-elite:map.compact.tooltip")
  host.connected_button("hacker-elite:map.disconnect.label")
  host.region("panel", 20, 30, 188, 100, "leave", "hacker-elite:map.disconnect.tooltip")
  host.route_map("worldmapsmall.tif", 10, 0, 0x112233, 0x334455)
  host.region("quiet", 240, 10, 30, 30, "ignore", "")
  return "form"
end

local function handle(state, action, connected)
  if action == "zoom" then host.command("expand", "") end
  if action == "leave" then host.command(connected and "disconnect" or "expand", "") end
  return state
end

return { open = function() return "alternate" end, compose = route.wrap(compose), handle = handle }
