-- SPDX-License-Identifier: GPL-3.0-or-later
local function widths(first, second)
  assert(host.bounds("svb_priority 0", "w") == first)
  assert(host.bounds("svb_priority 1", "w") == second)
end

local function run()
  assert(host.task_count() == 0 and not host.exists("svb_priority_mask 0"))
  host.run_tutorial()
  host.run_tutorial()
  assert(host.task_count() == 2 and host.priority(0) == 0.5 and host.priority(1) == 0.5)
  local first = host.control("svb_priority 0")
  local second = host.control("svb_priority 1")
  local increase = host.control("svb_increase 0")
  widths(0, 0)
  host.tick(250)
  widths(25, 25)
  host.tick(250)
  host.mouse("svb_increase 0", false)
  assert(host.priority(0) > 0.69 and host.priority(1) < 0.31)
  widths(50, 50)
  host.tick(500)
  widths(69, 29)
  host.mouse("svb_decrease 0", false)
  assert(host.priority(0) > 0.53 and host.priority(0) < 0.55)
  assert(host.priority(1) > 0.45 and host.priority(1) < 0.46)

  host.retire(0)
  host.tick(100)
  assert(host.task_count() == 1 and not host.exists("svb_priority 1"))
  local remaining = host.control("svb_priority 0")
  assert(remaining ~= first and remaining ~= second)
  local priority = host.priority(0)
  host.activate_retired(increase)
  host.tick(0)
  assert(host.priority(0) == priority and host.diagnostic() == "")
  host.retire(0)
  host.tick(100)
  assert(host.task_count() == 0 and not host.exists("svb_priority 0"))
  return nil
end

return { run = run }
