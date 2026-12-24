-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("live_selection", "hacker-elite:software-launcher", "")
  host.test("stale_selection", "hacker-elite:software-launcher", "")
  host.test("quick_launch", "hacker-elite:software-launcher", "quick-launch")
  return nil
end

local function route()
  assert(host.lookup("hud.software") == "hacker-elite:software-launcher")
  assert(host.event("hud.software", "action", "launch", 0, 0, false) == "launch")
  return nil
end

local function click(title, version)
  return host.menu_event("handle", host.open(), 3, "launch", "row", 30, 100, 140, title, version, false)
end

local function installed()
  host.stub_index_integer("file_type", 1, 1)
  host.stub_index_integer("file_type", 2, -1)
  host.stub_index_integer("file_type", 3, 2)
  host.stub_index_text("title", 3, "Revelation")
  host.stub_index_number("version", 3, 1.0)
end

local function live_selection()
  installed()
  host.expect_string_integer("play", "revelation.wav", 25)
  host.expect_string_integer("play", "runsoftware.wav", 100)
  host.expect_strings("launch", "hacker-elite:desktop.software.unavailable.title",
                      "hacker-elite:desktop.software.unavailable.body")
  assert(click("Revelation", 1.0) == "close")
  return nil
end

local function stale_selection()
  installed()
  assert(click("File_Copier", 1.0) == "close")
  assert(click("Revelation", 2.0) == "close")
  return nil
end

local function quick_launch()
  assert(click("File_Copier", 1.0) == "menu")
  return nil
end

return { cases = cases, route = route, live_selection = live_selection, stale_selection = stale_selection,
         quick_launch = quick_launch }
