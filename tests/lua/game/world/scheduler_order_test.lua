-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("queue_order", "hacker-elite:world.scheduler-order", "")
  host.test("full_batch", "hacker-elite:world.scheduler-order", "")
  return nil
end

local function queue_order()
  host.expect_integer("dispatch_event", 1)
  host.expect_integer("dispatch_event", 2)
  host.expect_integer("dispatch_event", 3)
  host.order(3)
  return nil
end

local function full_batch()
  for index = 1, 260 do
    host.expect_integer("dispatch_event", index)
  end
  host.order(260)
  return nil
end

return {cases = cases, queue_order = queue_order, full_batch = full_batch}
