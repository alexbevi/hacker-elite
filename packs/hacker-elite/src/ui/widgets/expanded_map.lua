-- SPDX-License-Identifier: GPL-3.0-or-later
local map, locations = (...).map_controls, (...).map_locations
local key = map.key .. "expanded."

local function toolbar(y)
  local function button(id, x, w, action)
    local prefix = key .. action
    host.text("worldmap_" .. id, prefix .. ".label", "centered-clipped-button", x, y, w, 15, action, prefix .. ".tooltip")
  end

  host.status_field("worldmap_texthelp", "Background", 235, y - 2, 340, 25, 50)
  button("saveconnection", 20, 50, "save")
  button("loadconnection", 75, 50, "load")
  button("zoomout", 150, 15, "zoom-out")
  host.slider("worldmap_zoom", 170, y, 50, 15, "zoom", key .. "zoom.label", key .. "zoom.tooltip", 10)
  button("zoomin", 225, 15, "zoom-in")
  button("cancel", 455, 70, "cancel")
  button("connect", 530, 70, "connect")
  host.connected(map.disconnectLabel, map.disconnectTip)
  host.image("worldmap_close", "close.tif", "close_h.tif", "close_c.tif",
    605, y + 1, 13, 13, 85, "close", key .. "close.tooltip")
end

local function compose(state, width, defcon, first, last, temporary_count)
  if first then return locations.present(first, last, temporary_count) end
  local w = width - 46
  local h = w * 316 // 595
  local image = defcon and "worldmaplarge_defcon.tif" or "worldmaplarge.tif"
  host.surface_with_localhost("worldmap_largemap", image, 23, 50, w, h, locations.action, 200, locations.localhost_id)
  toolbar(50 + h + 5)
  locations.configure()
  map.transition()
  host.edit_sound("addlink.wav", 25)
  return "form"
end

local function handle(state, action, connected, planned, saved, routed)
  if action == "save" then
    host.command("save", key .. "connection-saved")
  elseif action == "load" or action == locations.action then
    if connected then
      host.command("status", key .. "cannot-modify")
    elseif action == "load" then
      host.command(saved and "load" or "reset", "")
    else
      host.command(routed and "remove" or "append", "")
    end
  elseif action == "cancel" then
    host.command((connected or not planned) and "close" or "reset", "")
  elseif action == "connect" then
    host.command(connected and "disconnect" or "connect", "")
  elseif action == "close" or action == "zoom" or action == "zoom-in" or action == "zoom-out" then
    host.command(action, "")
  else
    return ""
  end
  return state
end

return {
  open = function() return "expanded" end,
  compose = map.withRoute(compose, { planned = true, factor = 2 }),
  handle = handle,
}
