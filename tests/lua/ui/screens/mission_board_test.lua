-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("scroll", "hacker-elite:mission-board", "")
  host.test("actions", "hacker-elite:mission-board", "")
  return nil
end

local function scroll()
  local input = host.list_input
  assert(host.open() == "0")
  assert(input("0", "select", true, 26, 40, false) == "0")
  assert(host.command() == "inspect" and host.argument() == "26")
  local bottom = input("0", "scroll", true, 40, 40, true)
  assert(bottom == "28")
  assert(input(bottom, "select", true, 12, 40, true) == bottom)
  assert(host.command() == "inspect" and host.argument() == "40")
  assert(input(bottom, "select", true, 13, 40, true) == "" and host.command() == "")
  assert(input(bottom, "refresh", true, 0, 24, true) == "12")
  assert(input(bottom, "refresh", true, 0, 0, false) == "0")
  return nil
end

local function actions()
  local input = host.list_input
  for _, action in ipairs({"accept", "contact"}) do
    assert(input("0", action, true, 0, 2, false) == "" and host.command() == "")
    assert(input("0", action, true, 0, 2, true) == "0" and host.command() == action)
  end
  assert(input("0", "return", true, 0, 2, true) == "" and host.command() == "")
  assert(input("0", "escape", false, 0, 2, true) == "0" and host.command() == "")
  assert(input("0", "escape", true, 0, 2, true) == "0" and host.command() == "close")
  assert(input("0", "exit", false, 0, 2, false) == "0" and host.command() == "close")
  return nil
end

return { cases = cases, scroll = scroll, actions = actions }
