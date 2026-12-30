-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("opening", "hacker-elite:tasks.lan-scan-flow", "")
  host.test("completion", "hacker-elite:tasks.lan-scan-flow", "")
  return nil
end

local function opening()
  local choose = host.choose
  assert(choose(true, "lan", true, false, 0, 0) == "start")
  assert(choose(true, "lan", false, false, 0, 0) == "unavailable")
  assert(choose(true, "non-lan", false, false, 0, 0) == "start")
  assert(choose(true, "unknown", false, false, 0, 0) == "unavailable")
  assert(choose(true, "lan", true, true, 300, 0) == "start")
  return nil
end

local function completion()
  local choose = host.choose
  assert(choose(false, "non-lan", false, false, 300, 0) == "settle-empty")
  assert(choose(false, "non-lan", false, true, 300, 0) == "finish-empty")
  assert(choose(false, "lan", true, false, 300, 299) == "discover")
  assert(choose(false, "lan", true, false, 300, 300) == "finish")
  return nil
end

return { cases = cases, opening = opening, completion = completion }
