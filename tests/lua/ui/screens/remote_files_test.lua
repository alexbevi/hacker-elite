-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("targeting", "hacker-elite:remote-files", "")
  host.test("navigation", "hacker-elite:remote-files", "")
  return nil
end

local function expect(action, index, count, can_close, current, command)
  local state = host.open()
  local result = host.list_input(state, action, can_close, index, count, current)
  assert(result == (command and state or ""))
  assert(host.command() == (command or "") and host.argument() == "")
end

local function targeting()
  expect("pick", 15, 2, true, true, "target")
  expect("pick", 1, 0, true, false, "target")
  expect("pick", 0, 40, true, true)
  expect("pick", 16, 40, true, true)
  expect("header", 0, 40, true, true)
  return nil
end

local function navigation()
  expect("scroll", 25, 40, false, true, "scroll")
  expect("scroll", 26, 40, true, true)
  expect("scroll", 1, 40, true, false)
  expect("escape", 0, 0, true, true, "close")
  expect("close", 0, 0, true, false, "close")
  expect("escape", 0, 0, true, false)
  expect("close", 0, 0, false, true)
  expect("escape", 0, 0, false, true)
  return nil
end

return { cases = cases, targeting = targeting, navigation = navigation }
