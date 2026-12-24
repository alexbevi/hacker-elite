-- SPDX-License-Identifier: GPL-3.0-or-later
local title, capacity = "memory_title", "memory_capacity"
local row, next_row = "memory_block 0", "memory_block 1"

local function click(id)
  host.mouse(id, false)
end

local function channels(x, y)
  local color = host.rgb(x, y)
  return color >> 16, color >> 8 & 255, color & 255
end

local function palettes()
  local r, g, b = channels(765, 241)
  assert(g > r + 80 and g > b + 80)
  r, g, b = channels(765, 271)
  assert(math.abs(r - g) < 3 and math.abs(g - b) < 3)
  return nil
end

local function inspect()
  local remote = host.control("linksscreen_link 0")
  assert(host.exists(title) and host.exists("memory_block 47") and not host.exists("memory_block 48"))
  assert(host.exists("scrollup memory_scroll") and host.exists("worldmap_smallmap"))
  assert(host.caption(capacity) == "Memory Capacity : 128 GigaQuads")
  assert(host.bounds(row, "x") == 733 and host.bounds(row, "y") == 237)
  assert(host.bounds(row, "w") == 264 and host.bounds(next_row, "y") == 247)

  local top, bottom = host.rgb(763, 240), host.rgb(763, 260)
  local current = host.current()
  host.move(next_row)
  assert(host.current() == current)
  assert(host.rgb(763, 240) ~= top and host.rgb(763, 260) ~= bottom)
  assert(host.rgb(800, 247) ~= host.rgb(800, 257))
  host.mouse(next_row, true)
  click(next_row)
  assert(host.silent() and host.unchanged())

  host.set_speed(0)
  host.mouse("scrollbar memory_scroll", true)
  host.show_modal()
  click("msgbox_close")
  host.release_at(1003, 690)
  local r, _, b = channels(765, 250)
  assert(r > b)
  host.remember_rows()
  local retired = host.control(row)
  click("hud_finance")
  assert(not host.exists(title) and host.exists("finance_title"))
  click("hud_memory")
  assert(host.same_rows())
  host.activate_retired(retired)
  assert(host.diagnostic() == "" and host.exists(title))

  host.shrink()
  host.tick(100)
  assert(host.caption(capacity) == "Memory Capacity : 128 GigaQuads")
  host.set_speed(1)
  host.tick(1)
  assert(host.caption(capacity) == "Memory Capacity : 50 GigaQuads")
  r, _, b = channels(765, 710)
  assert(r > b)
  click(title)
  assert(not host.exists(title) and host.control("linksscreen_link 0") == remote)
  host.expect_close(25)
  click("hud_memory")
  click("worldmap_smallmap")
  assert(not host.exists(title) and host.exists("worldmap_largemap"))
  return nil
end

local function siblings()
  click("linksscreen_link 1")
  local number = host.control("dialler.number")
  assert(host.exists(title))
  click("hud_hardware")
  click("hw_showgateway")
  click("hud_memory")
  local memory = host.control(title)
  assert(host.exists("gateway_background") and not host.exists("worldmap_smallmap"))
  assert(host.control("dialler.number") == number)
  click("gateway_close")
  assert(host.control(title) == memory and host.exists("worldmap_smallmap"))
  assert(host.control("dialler.number") == number)
  click(title)
  assert(not host.exists(title) and host.control("dialler.number") == number)
  return nil
end

local function ruined()
  assert(host.ink(733, 283, 264, 14, 254) > 10)
  return nil
end

local function replacement()
  assert(not host.exists(title) and not host.exists(row))
  assert(host.bounds("compact_0", "x") == 740 and host.bounds("compact_1", "y") == 240)
  assert(not host.exists("compact_2"))
  local r, g, b = channels(741, 225)
  assert(r < 5 and g < 5 and b > 250)
  click("compact_0")
  assert(host.exists("dismiss_memory") and host.silent())
  click("dismiss_memory")
  assert(not host.exists("compact_0"))
  host.expect_close(40)
  return nil
end

return { palettes = palettes, inspect = inspect, siblings = siblings, ruined = ruined, replacement = replacement }
