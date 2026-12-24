-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(id)
  host.mouse(id, false)
end

local function bounds(id, x, y, w, h)
  assert(host.bounds(id, "x") == x and host.bounds(id, "y") == y, id)
  assert(host.bounds(id, "w") == w and host.bounds(id, "h") == h, id)
end

local function entry()
  local remote = host.control("linksscreen_link 0")
  local header = host.control("hud_date")
  click("hw_showgateway")
  assert(not host.exists("hw_title") and not host.exists("worldmap_smallmap"))
  assert(host.control("linksscreen_link 0") == remote and host.control("hud_date") == header)
  bounds("gateway_background", 20, 50, 960, 560)
  bounds("gateway_title", 25, 55, 100, 30)
  bounds("gateway_close", 965, 52, 13, 13)
  bounds("gateway_picture", 400, 230, 201, 201)
  local filled, empty = "gateway_cpu 0", "gateway_cpu 2"
  bounds(filled, 405, 235, 32, 32)
  bounds("gateway_memory 2", 450, 295, 10, 25)
  bounds("gateway_security 0", 500, 295, 32, 32)
  bounds("gateway_modem", 410, 350, 50, 20)
  bounds("gateway_power", 500, 350, 40, 30)
  assert(host.tooltip(filled) == "CPU ( 10 Ghz )" and host.tooltip(empty) == "Empty CPU slot")
  assert(host.tooltip("gateway_memory 2") == "Memory (8 Gqs)")
  assert(host.tooltip("gateway_memory 3") == "Empty memory slot")
  assert(host.tooltip("gateway_security 0") == "Guard" and host.tooltip("gateway_security 1") == "Empty security slot")
  assert(host.tooltip("gateway_modem") == "Modem (7Gqs)")
  assert(host.tooltip("gateway_power") == "Power Supply Unit")
  assert(host.rgb(410, 240) == 0xc80a14 and host.rgb(490, 240) == 0x0a141e)
  assert(host.rgb(1000, 40) == host.color("Background"))
  host.mouse(filled, true)
  assert(host.pressed(filled) and host.rgb(405, 235) == 0xffffff)
  click(filled)
  host.mouse(empty, true)
  assert(host.pressed(empty) and host.rgb(485, 235) == 0x0a141e)
  click(empty)
  host.expect_close(25)
  local picture = host.control("gateway_picture")
  click("linksscreen_link 0")
  assert(host.control("gateway_picture") == picture and not host.exists("worldmap_smallmap") and not host.modal())
  assert(host.rgb(967, 54) == 0x14b4b4)
  host.mouse("gateway_close", true)
  assert(host.rgb(967, 54) == 0x141eb4)
  click("gateway_close")
  assert(not host.exists("gateway_picture") and host.exists("worldmap_smallmap"))
  assert(host.control("linksscreen_link 0") == remote)
  host.expect_close(25)
  return nil
end

local function expanded()
  click("worldmap_smallmap")
  click("hud_hardware")
  click("hw_showgateway")
  local overlay = host.control("gateway_background")
  assert(not host.exists("worldmap_largemap") and not host.exists("worldmap_smallmap"))
  host.sounds("sounds/close.wav", 25)
  click("hud_hardware")
  local hardware = host.control("hw_title")
  click("hw_showgateway")
  assert(host.control("hw_title") == hardware and host.control("gateway_background") == overlay and host.silent())
  click("gateway_close")
  assert(host.control("hw_title") == hardware and host.exists("worldmap_smallmap") and not host.exists("worldmap_largemap"))
  host.expect_close(25)
  return nil
end

local function replacement()
  local map = host.control("worldmap_smallmap")
  click("hw_showgateway")
  host.expect_close(25)
  assert(not host.exists("gateway_picture") and not host.exists("worldmap_smallmap"))
  bounds("custom_slot", 285, 265, 40, 30)
  assert(host.tooltip("custom_slot") == "Power Supply Unit" and host.rgb(286, 266) == 0x1e50aa)
  click("inspect")
  assert(host.exists("dismiss") and host.silent())
  click("dismiss")
  host.expect_close(40)
  assert(not host.exists("custom_slot") and host.control("worldmap_smallmap") == map)
  return nil
end

local function large()
  click("hw_showgateway")
  bounds("gateway_picture", -50, 230, 1101, 201)
  assert(host.rgb(50, 240) == 0x0a141e)
  assert(host.tooltip("gateway_memory 1023") == "Memory (8 Gqs)")
  assert(not host.exists("gateway_memory 1024"))
  assert(host.exists("gateway_cpu 31") and host.exists("gateway_security 63") and host.exists("gateway_power"))
  click("gateway_close")
  assert(not host.exists("gateway_memory 1023") and host.exists("worldmap_smallmap"))
  return nil
end

return { entry = entry, expanded = expanded, replacement = replacement, large = large }
