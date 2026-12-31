-- SPDX-License-Identifier: GPL-3.0-or-later

local function play()
  local suffix = " " .. host.instance()
  local title = "tutorial_title" .. suffix
  local body = "tutorial_text" .. suffix
  local next_button = "tutorial_next" .. suffix
  local advance = "tutorial_advance" .. suffix
  local close = "tutorial_close" .. suffix
  local skip = "tutorial_skip" .. suffix
  host.tick(500)
  local lesson = host.lesson()
  local revision = host.revision()
  local visible = host.caption(body)
  local cpu = host.control("svb_priority 0")
  local old_next = host.control(next_button)
  local x = host.bounds(title, "x")
  local y = host.bounds(title, "y")
  local growth = host.bounds(body, "h") - 50
  assert(lesson ~= "" and visible ~= "", "Tutorial did not reach a visible lesson")
  assert(growth > 0 and host.bounds(next_button, "y") == y + 47 + growth)
  assert(host.bounds(skip, "y") == y)

  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.lesson() == lesson and host.revision() == revision and host.caption(body) == visible)
  assert(host.control("svb_priority 0") == cpu and host.bounds(title, "x") == x + 20)
  assert(host.caption(title) == "Reloaded Tutorial" and host.exists(advance) and not host.exists(next_button))
  assert(host.bounds(advance, "y") == y + 47 and host.bounds(skip, "y") == y + growth)
  host.activate_retired(old_next)
  host.tick(200)
  assert(host.revision() == revision, "Retired Tutorial Next advanced the lesson")
  assert(#host.caption(body) > #visible, "Caption reveal did not continue")

  local accepted = host.control(advance)
  host.select_manifest("software-tutorial-reload", "bad")
  host.point_at(title)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "fixture Tutorial reveal rejection"))
  assert(host.lesson() == lesson and host.revision() == revision)
  assert(host.control(advance) == accepted and host.control("svb_priority 0") == cpu)
  host.dismiss()

  host.select_manifest("software-tutorial-reload", "bad-anchor")
  host.point_at(title)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid tutorial body anchor"))
  assert(host.control(advance) == accepted and host.bounds(skip, "y") == y + growth)
  host.dismiss()

  host.mouse(advance, false)
  host.tick(100)
  assert(host.lesson() ~= lesson and host.lesson() ~= "" and host.control("svb_priority 0") == cpu)
  assert(host.bounds(body, "h") == 50 and host.bounds(skip, "y") == y)
  host.mouse(close, false)
  host.tick(1)
  assert(not host.exists(close) and not host.exists("svb_priority 0"))
  return nil
end

return {play = play}
