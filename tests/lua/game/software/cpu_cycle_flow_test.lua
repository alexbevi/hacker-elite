-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:tasks.cpu-cycle-flow"
  host.test("stops_when_traversal_ends", target, "")
  host.test("stops_at_visit_limit", target, "")
  return nil
end

local function stops_when_traversal_ends()
  host.expect_index_integer("dispatch_next", 0, 3)
  host.expect_index_integer("dispatch_next", 3, 1)
  host.expect_index_integer("dispatch_next", 1, 0)
  return host.run(256)
end

local function stops_at_visit_limit()
  host.expect_index_integer("dispatch_next", 0, 1)
  host.expect_index_integer("dispatch_next", 1, 2)
  return host.run(2)
end

return {
  cases = cases,
  stops_when_traversal_ends = stops_when_traversal_ends,
  stops_at_visit_limit = stops_at_visit_limit,
}
