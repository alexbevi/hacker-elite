-- SPDX-License-Identifier: GPL-3.0-or-later
local function name_pixels()
  return host.pixels(478, 227, 420, 56)
end

local function detail_pixels()
  return host.pixels(478, 298, 420, 180)
end

local function reveal()
  local blank = name_pixels()
  local empty = detail_pixels()
  host.click("makers_morris", 3050)
  assert(not host.animating() and not host.exists("makers_name"))
  assert(host.caption("makers_delay") == "Chris Delay")
  local normal = host.pixels(110, 218, 310, 48)
  host.move(130, 240, 3100)
  assert(host.animating() and detail_pixels() ~= empty)
  assert(host.pixels(110, 218, 310, 48) ~= normal)
  host.update(3199)
  assert(name_pixels() == blank and host.caption("makers_name") == "")
  host.update(3200)
  assert(name_pixels() ~= blank and host.caption("makers_name") == "C")
  host.move(140, 240, 3250)
  host.move(10, 100, 3300)
  host.update(3300)
  assert(host.caption("makers_name") == "Ch")
  host.move(130, 240, 3500)
  host.update(4200)
  assert(host.caption("makers_name") == "Chris Delay", "incomplete first name")
  assert(not host.animating(), "another animation remained active with the name complete")
  assert(name_pixels() ~= blank and host.pixels(110, 218, 310, 48) ~= normal)

  local previous = detail_pixels()
  assert(host.caption("makers_knottenbelt") == "John Knottenbelt")
  host.move(130, 430, 4300)
  assert(host.animating() and name_pixels() == blank and detail_pixels() ~= previous)
  host.update(4400)
  assert(host.caption("makers_name") == "J")
  host.move(130, 360, 4450)
  assert(host.caption("makers_name") == "" and name_pixels() == blank)
  host.update(4550)
  assert(host.caption("makers_name") == "M")
end

local function original()
  reveal()
  local normal = host.pixels(750, 613, 148, 42)
  host.move(810, 630, 4560)
  assert(host.pixels(750, 613, 148, 42) ~= normal)
  host.click("makers_exit", 4600)
end

local function replacement()
  host.move(130, 240, 3100)
  host.update(3200)
  assert(host.caption("makers_name") == "C")
  host.reload(3210)
  assert(not host.exists("makers_delay") and not host.animating())
  host.move(50, 55, 3300)
  host.move(51, 55, 3310)
  host.update(3324)
  assert(host.caption("heading") == "")
  host.update(3325)
  assert(host.caption("heading") == "T")
  host.move(50, 130, 3330)
  assert(host.exists("msgbox_close") and host.caption("heading") == "T")
  host.click("msgbox_close", 3340)
  host.update(3350)
  assert(host.caption("heading") == "To")
  host.click("leave", 3400)
end

local function run(custom)
  host.click("pi", 3000)
  assert(host.screen() == "credits" and not host.live())
  assert(not host.exists("recovery_quicksave 0") and not host.exists("obituary_mainmenu"))
  if custom then replacement() else original() end
  assert(host.screen() == "login")
  return nil
end

return { run = run }
