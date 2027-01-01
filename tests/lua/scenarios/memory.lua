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

  host.mouse("scrollbar memory_scroll", true)
  host.remember_rows()
  host.focus_lost()
  host.move_at(1003, 690)
  assert(host.same_rows(), "Memory continued scrolling after focus loss")
  host.release_at(1020, 730)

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

local function reload_manifest(name)
  host.select_manifest("alternate-memory", name)
  host.key("F5", false)
end

local function wait_until(predicate)
  for _ = 1, 100 do
    if predicate() then return true end
    host.tick(100)
  end
  return predicate()
end

local function reload()
  host.key("Ctrl+Alt+F5", false)
  click("hud_memory")
  click("hud_memory")
  local memory = host.control(title)
  local toolbar = host.control("hud_memory")
  host.key("Ctrl+Alt+F5", false)
  assert(not host.modal() and host.control("hud_memory") ~= toolbar)
  assert(host.control(title) == memory)

  click("hud_software")
  host.tick(600)
  host.move("hud_swmenu 1")
  click("hud_swmenu 1")
  host.tick(500)
  local tool = host.find_control("hud_software ", "File_Deleter")
  assert(tool ~= "", "File Deleter is absent from the launcher")
  host.move(tool)
  click(tool)
  local remote = host.control("linksscreen_link 0")
  click("scrolldown memory_scroll")
  click("scrolldown memory_scroll")
  host.move("memory_block 38")
  click("memory_block 38")
  local diagnostic = host.diagnostic()
  assert(diagnostic == "", diagnostic)
  assert(host.remember_target(), "Memory did not target the scrolled slot")
  host.move(row)

  local old = host.control(title)
  local old_row = host.control(row)
  reload_manifest("invalid")
  local error = host.diagnostic()
  assert(host.modal() and host.contains(error, "Rejected layout"), error)
  assert(host.control(title) == old and host.control(row) == old_row)
  assert(not host.exists("partial") and host.same_target())
  click("msgbox_close")

  reload_manifest("invalid-viewport")
  error = host.diagnostic()
  assert(host.modal() and host.contains(error, "viewport") and host.contains(error, "outside supported range"), error)
  assert(host.control(title) == old and host.control(row) == old_row and host.same_target())
  click("msgbox_close")

  host.down(title)
  reload_manifest("replacement")
  assert(host.diagnostic() == "" and not host.exists(title) and host.exists("reload_memory"))
  assert(host.control("linksscreen_link 0") == remote and host.same_target())
  local r, g, b = channels(741, 225)
  assert(r < 5 and g < 5 and b > 250)
  r, g, b = channels(740, 225)
  assert(r < 5 and g < 5 and b > 250, "Replacement retained the previous group outline")
  r, g, b = channels(741, 245)
  assert(b < 250)
  host.release_at(741, 191)
  host.activate_retired(old)
  assert(host.exists("reload_memory") and host.same_target())

  assert(wait_until(function() return host.file_at(40) == "" end))
  assert(host.file_at(0) == "Grouped" and host.exists("reload_memory"))
  assert(wait_until(host.target_ready))
  assert(host.file_at(2) == "Grouped" and host.file_at(3) == "")
  click("replacement_1")
  assert(host.remember_target(), "The replacement did not redirect the empty row to the visible file")
  assert(wait_until(function() return host.file_at(0) == "" end))
  assert(host.file_at(15) == "File_Deleter")
  click("reload_memory")
  click("hud_memory")
  assert(host.exists("reload_memory") and not host.exists(title))
  reload_manifest("jump-viewport")
  assert(host.diagnostic() == "" and host.exists(title) and host.control("linksscreen_link 0") == remote)
  r, g, b = channels(765, 241)
  assert(r > g + 80 and r > b + 80, "Viewport did not jump to the installed program")
  r, g, b = channels(763, 241)
  assert(r > 200 and g > 200 and b > 200, "Viewport did not highlight the program group")
  reload_manifest("original")
  assert(host.exists(title) and host.control("linksscreen_link 0") == remote)
  return nil
end

return {
  palettes = palettes, inspect = inspect, siblings = siblings, ruined = ruined,
  replacement = replacement, reload = reload,
}
