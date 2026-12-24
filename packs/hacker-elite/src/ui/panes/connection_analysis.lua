-- SPDX-License-Identifier: GPL-3.0-or-later
local pane = (...).inspection
local key = "hacker-elite:desktop.connection-analysis."
local names = { "proxy", "firewall", "encrypter", "monitor" }
local capacity, route_y = 3, 345
local gateway = { id = "analysis_gateway", x = 746, y = 227 }
local remote = { id = "analysis_remote", x = 954, y = 452 }
local endpoint_size, badge_size = 40, 32

local function device(row)
  return "analysis_system " .. (row - 1)
end

local function icon(name, background)
  local path = "analyser/" .. name
  host.icon_set(name, path .. ".tif", path .. "_h.tif", path .. "_c.tif", background or "")
end

local function frame()
  host.capacity(capacity)
  host.close_sound("close.wav", 25)
  host.shape("localint_background", "panel", 724, 192, 292, 386, "", "")
  host.text("analysis_close", key .. "title", "text-button", 731, 199, 278, 20, "close", key .. "close-tooltip")
  icon("localhost")
  icon("remotehost")
  icon("secure", "Background")
  icon("nonsecure", "Background")
  host.icon_set("unknown", "analyser/unknown.tif", "", "", "Background")
  host.node(gateway.id, "")
  host.node(remote.id, "")
  for row = 1, capacity do host.node(device(row), "select") end
end

local function dash(x, y, tx, ty, color, offset)
  host.dash(x, y, tx, ty, color, 8, 3, offset or 0, 70)
end

local function route()
  local from, to = gateway.x + endpoint_size // 2, remote.x + endpoint_size // 2
  local top = gateway.y + endpoint_size
  local ink = 0xe0ebff
  dash(from, top, from, route_y, ink)
  dash(from, route_y, to, route_y, ink, route_y - top)
  dash(to, route_y, to, remote.y, ink, route_y - top + to - from)
end

local function outline(x, y)
  local left, right, top, bottom = x - 5, x + badge_size + 5, y - 5, y + badge_size + 5
  local red = 0xff2c2c
  dash(left, top, right, top, red)
  dash(right, top, right, bottom, red)
  dash(right, bottom, left, bottom, red)
  dash(left, bottom, left, top, red)
end

local function legend(id, label, x, y, w, h, arg, value, status)
  host.legend(id, key .. label, x, y, w, h, arg or "", value or "", status and key .. status or "", "system")
end

local function endpoint(point, image)
  host.place(point.id, image, point.x, point.y, endpoint_size, endpoint_size, 0)
end

local function badge(row, count, revealed, monitored)
  local id = device(row)
  local x, y = 854 + (2 * row - count - 1) * 41, route_y - 16
  local above = count > 1 and row == count
  local image, label, status = "unknown", "scanning", nil
  if revealed then
    status = host.bypassed(row) and "bypassed" or host.enabled(row) and "active" or "disabled"
    image = status == "active" and "secure" or "nonsecure"
    label = names[host.device_type(row)] or "unknown"
  end
  host.place(id, image, x, y, badge_size, badge_size, row)
  legend(id, label, x - 26, above and y - 22 or y + badge_size + 6, 84, 18, nil, nil, status)
  if monitored then outline(x, y) end
end

local function compose(phase, initial, now, connected, name, available, count, monitor, flagged)
  if initial then frame() end
  endpoint(gateway, "localhost")
  legend(gateway.id, "gateway", 796, 235, 210, 24)
  if not connected then
    legend(remote.id, "disconnected", 735, 457, 211, 30)
    return "diagram"
  end
  endpoint(remote, "remotehost")
  legend(remote.id, "remote", 735, 457, 211, 30, "host", name)
  route()
  if not available or count > capacity then
    legend("", "unavailable", 735, 385, 269, 22)
    return "diagram"
  end
  host.after(4000 - now % 1000, "revealed")
  if count == 0 then legend("", "no-systems", 735, 385, 269, 22) end
  for row = 1, count do
    badge(row, count, phase == "revealed", monitor == 2 and flagged == row - 1)
  end
  return "diagram"
end

local function handle(state, action, _, row)
  if action ~= "select" then return pane.handle(state, action) end
  if row < 1 or row > capacity then return "" end
  host.command("target", "")
  return state
end

return { open = pane.open, compose = compose, handle = handle }
