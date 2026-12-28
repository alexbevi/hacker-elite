-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("live_indices", "hacker-elite:tasks.cpu-traversal", "")
  return nil
end

local function live_indices()
  assert(host.next_task(0, 0) == 0)
  assert(host.next_task(0, 3) == 1)
  assert(host.next_task(1, 3) == 2)
  assert(host.next_task(2, 2) == 0, "Removal at or before the cursor skips the shifted entry")
  assert(host.next_task(2, 3) == 3, "An appended entry can extend the active cycle")
  assert(host.next_task(3, 1) == 0)
  return nil
end

return {cases = cases, live_indices = live_indices}
