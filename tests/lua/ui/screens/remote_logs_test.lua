-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("window", "hacker-elite:remote-logs", "")
  host.test("closing", "hacker-elite:remote-logs", "")
  return nil
end

local function expect(action, index, count, can_close, current, command, site, argument)
  local state = host.open()
  local result = host.log_input(state, action, can_close, index, count, current, site or "computer")
  assert(result == (command and state or ""))
  assert(host.command() == (command or "") and host.argument() == (argument or ""))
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
  expect("escape", 0, 0, true, true, "close", "computer", "logs.parent")
  expect("close", 0, 0, true, false, "close", "lan-main", "logs.parent")
  expect("escape", 0, 0, true, true, "close", "statement", "bank.customer-menu")
  expect("close", 0, 0, true, true, "close", "statement", "bank.customer-menu")
  expect("close", 0, 0, false, false, nil, "statement")
  expect("escape", 0, 0, true, false)
  expect("close", 0, 0, false, true)
  expect("escape", 0, 0, false, true)
  return nil
end

return { cases = cases, window = window, closing = closing }
