-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("selection", "hacker-elite:quicksaves", "")
  host.test("replacement", "hacker-elite:quicksaves", "moved-slots")
  return nil
end

local function route()
  assert(host.lookup("quicksaves") == "hacker-elite:quicksaves")
  assert(host.collection() == "slots")
  assert(host.event("quicksaves", "key", "Return", 0, 0, false) == "")
  assert(host.event("quicksaves", "action", "3", 0, 0, false) == "3")
  return nil
end

local function select_slot(state, action, recovery, expected)
  assert(host.handle(state, action, recovery) == state)
  assert(host.command() == "select" and host.argument() == expected)
end

local function selection()
  local state = host.open()
  assert(host.handle(state, "inspect", true) == "" and host.command() == "")
  select_slot(state, "5", true, "5")
  select_slot(state, "2", false, "2")
  return nil
end

local function replacement()
  select_slot(host.open(), "first", true, "1")
  return nil
end

return { cases = cases, route = route, selection = selection, replacement = replacement }
