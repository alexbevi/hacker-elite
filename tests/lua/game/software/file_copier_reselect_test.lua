-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("waiting_phases", "hacker-elite:tasks.file-copier-reselect", "")
  host.test("work_outcomes", "hacker-elite:tasks.file-copier-reselect", "")
  return nil
end

local function waiting_phases()
  assert(host.pickup(0, "none"))
  assert(host.pickup(0, "clear-source"))
  assert(not host.pickup(1, "none"))
  assert(host.pickup(2, "none"))
  assert(not host.pickup(3, "none"))
  return nil
end

local function work_outcomes()
  assert(host.select_pickup(0, "clear-source", true, true))
  assert(host.select_pickup(2, "none", true, true))
  assert(not host.select_pickup(1, "none", true, true))
  assert(not host.select_pickup(3, "none", true, true))
  assert(not host.select_pickup(2, "none", false, true))
  assert(not host.select_pickup(2, "none", true, false))
  assert(not host.select_pickup(2, "retire", true, true))
  return nil
end

return { cases = cases, waiting_phases = waiting_phases, work_outcomes = work_outcomes }
