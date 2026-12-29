-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("live_selection", "hacker-elite:software-launcher", "")
  host.test("stale_selection", "hacker-elite:software-launcher", "")
  host.test("unavailable_feedback", "hacker-elite:software-launcher", "")
  host.test("quick_launch", "hacker-elite:software-launcher", "quick-launch")
  return nil
end

local function click(title, version)
  return host.menu_event("handle", host.open(), 3, "launch", "row", 30, 100, 140, title, version, false)
end

local function live_selection()
  host.expect_service("row_installed", true)
  host.expect_string_integer("play", "revelation.wav", 25)
  host.expect_string_integer("play", "runsoftware.wav", 100)
  host.expect_call("request_launch")
  assert(click("Revelation", 1.0) == "close")
  return nil
end

local function stale_selection()
  host.expect_service("row_installed", false)
  assert(click("Revelation", 1.0) == "close")
  return nil
end

local function unavailable_feedback()
  host.expect_strings("notice", "hacker-elite:desktop.software.unavailable.title",
                      "hacker-elite:desktop.software.unavailable.body")
  assert(host.software_launch_feedback("unavailable", "Revelation", 1.0) == nil)
  return nil
end

local function quick_launch()
  assert(click("File_Copier", 1.0) == "menu")
  return nil
end

return { cases = cases, live_selection = live_selection, stale_selection = stale_selection,
         unavailable_feedback = unavailable_feedback, quick_launch = quick_launch }
