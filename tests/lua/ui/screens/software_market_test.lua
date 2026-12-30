-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("selection", "hacker-elite:software-market", "")
  host.test("checkout", "hacker-elite:software-market", "")
  return nil
end

local function selection()
  local start = host.open()
  assert(start == "0")
  assert(host.choice(start, "choose", false, 27, 27, 0, 0, 0) == "")
  local second = host.choice(start, "scroll", false, 5, 27, 0, 0, 0)
  assert(second == "1")
  assert(host.choice(second, "refresh", false, 0, 27, 0, 0, 0) == second and host.command() == "")
  assert(host.choice(second, "choose", false, 25, 27, 0, 0, 0) == second)
  assert(host.command() == "inspect" and host.argument() == "26:1")
  assert(host.choice(second, "next", true, 0, 27, 1, 2, 3) == second)
  assert(host.argument() == "1:3")
  assert(host.choice(second, "next", true, 0, 27, 1, 3, 3) == "")
  assert(host.choice(second, "previous", true, 0, 27, 1, 1, 3) == "")
  assert(host.choice(second, "previous", true, 0, 27, 1, 3, 3) == second)
  assert(host.argument() == "1:2")
  return nil
end

local function checkout()
  local state = host.open()
  assert(host.choice(state, "purchase", true, 0, 27, 0, 0, 0) == "")
  assert(host.command() == "")
  assert(host.choice(state, "requote", false, 0, 27, 27, 1, 1) == "1")
  assert(host.command() == "")
  assert(host.choice("1", "requote", false, 0, 27, 1, 1, 1) == state)
  assert(host.choice(state, "purchase", false, 0, 27, 23, 1, 1) == state)
  assert(host.command() == "purchase")
  assert(host.choice(state, "escape", false, 0, 27, 23, 1, 1) == state)
  assert(host.command() == "close")
  return nil
end

return { cases = cases, selection = selection, checkout = checkout }
