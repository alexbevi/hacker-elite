-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("window", "hacker-elite:remote-logs", "")
  host.test("closing", "hacker-elite:remote-logs", "")
  return nil
end

local function expect(action, index, count, can_close, current, command)
  local state = host.open()
  local result = host.list_input(state, action, can_close, index, count, current)
  assert(result == (command and state or ""))
  assert(host.command() == (command or "") and host.argument() == "")
end

local function window()
  expect("scroll", 3, 18, true, true, "scroll")
  expect("scroll", 4, 18, true, true)
  expect("scroll", 0, 14, true, true)
  expect("pick", 15, 2, true, true, "target")
  expect("pick", 1, 0, false, false, "target")
  expect("pick", 0, 17, true, true)
  expect("pick", 16, 17, true, true)
  expect("header", 0, 17, true, true)
  return nil
end

local function closing()
  expect("escape", 0, 0, true, true, "close")
  expect("close", 0, 0, true, false, "close")
  expect("escape", 0, 0, true, false)
  expect("close", 0, 0, false, true)
  expect("escape", 0, 0, false, true)
  return nil
end

return { cases = cases, window = window, closing = closing }
