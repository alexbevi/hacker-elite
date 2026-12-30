-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("system", "hacker-elite:tasks.lan-probe-flow", "")
  host.test("links", "hacker-elite:tasks.lan-probe-flow", "")
  return nil
end

local function system()
  local choose = host.choose
  assert(choose("before", "system", false, true, 70, 0) == "discover")
  assert(choose("after", "system", false, false, 70, 69) == "continue")
  assert(choose("after", "system", true, true, 70, 10) == "links")
  assert(choose("after", "system", true, false, 70, 70) == "unavailable")
  assert(choose("after", "system", false, false, 70, 70) == "finish")
  return nil
end

local function links()
  local choose = host.choose
  assert(choose("before", "links", true, false, 100, 10) == "unavailable")
  assert(choose("before", "links", true, true, 100, 10) == "discover")
  assert(choose("after", "links", true, true, 100, 99) == "continue")
  assert(choose("after", "links", true, true, 100, 100) == "finish")
  return nil
end

return { cases = cases, system = system, links = links }
