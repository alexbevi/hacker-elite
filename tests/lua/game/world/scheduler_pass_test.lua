-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("remaining_count", "hacker-elite:world.scheduler-pass", "")
  return nil
end

local function remaining_count()
  assert(not host.second_pass(0, 0))
  assert(not host.second_pass(4, 4))
  assert(host.second_pass(0, 1))
  assert(host.second_pass(4, 3))
  return nil
end

return { cases = cases, remaining_count = remaining_count }
