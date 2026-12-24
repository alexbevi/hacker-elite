-- SPDX-License-Identifier: GPL-3.0-or-later
local white = 0xffffff

local function timing(defcon)
  local background = defcon and 0x465a6e or 0x14283c
  host.tick(100, 1)
  host.tick(101, 1)
  host.tick(201, 1)
  assert(host.pixel(782, 52) == white, "Equality advanced the stipple")
  host.tick(202, 1)
  assert(host.pixel(782, 52) == background and host.pixel(783, 52) == white)
  host.tick(5000, 0)
  assert(host.pixel(783, 52) == white, "Paused stipple advanced")
  host.tick(5000, 1)
  host.tick(5101, 1)
  assert(host.pixel(784, 52) == white and host.pixel(783, 52) == background,
    "Resume caught up or consumed the paused boundary")
  return nil
end

local function connected()
  local strip = "worldmap_connect"
  host.pointer(strip, "move", 5204)
  assert(host.current(strip) and host.caption(strip) == "Disconnect")
  assert(host.tooltip() == "Break the connection to your current remote host")
  host.pointer(strip, "down", 5205)
  assert(host.state(strip) == "pressed")
  host.pointer(strip, "up", 5206)
  assert(host.request() == "disconnect" and host.connected())
  host.pointer("worldmap_smallmap", "up", 5207)
  host.remove_hop()
  assert(host.request() == "", "Changed route delivered queued action")
  host.disconnect()
  host.tick(5208, 1)
  host.pointer("worldmap_smallmap", "move", 5208)
  local tip = host.tooltip()
  host.pointer(strip, "move", 5209)
  host.pointer(strip, "down", 5210)
  host.pointer(strip, "up", 5211)
  assert(host.request() == "" and host.state(strip) == "normal" and host.tooltip() == tip)
  assert(host.caption(strip) == "" and host.pixel(800, 165) == 0x0a141e)
  return nil
end

local function replacement()
  assert(host.pixel(20, 30) == 0x112233 and host.pixel(100, 80) == 0x14283c)
  host.tick(11, 1)
  host.tick(22, 1)
  assert(host.pixel(51, 61) == 0x55ddaa and host.pixel(56, 61) == 0xaa44ee and host.pixel(55, 61) == 0x14283c)
  host.pointer("quiet", "up", 23)
  assert(host.request() == "")
  host.pointer("toggle", "up", 24)
  assert(host.request() == "expand")
  host.pointer("panel", "move", 25)
  assert(host.pixel(20, 30) == 0x334455)
  host.pointer("panel", "up", 26)
  assert(host.request() == "disconnect" and host.connected())
  host.disconnect()
  host.tick(27, 1)
  host.pointer("toggle", "up", 28)
  assert(host.caption("toggle") == "" and host.request() == "")
  assert(host.pixel(83, 93) == 0x55ddaa, "Replacement lost the planned route")
  host.pointer("panel", "up", 29)
  assert(host.request() == "expand")
  return nil
end

return { timing = timing, connected = connected, replacement = replacement }
