-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.scheduler-flow"
  host.test("single_batch", target, "")
  host.test("follow_up_batch", target, "")
  return nil
end

local function check_batches(follow_up)
  host.stub_flag("should_dispatch_follow_up", "world.scheduler-pass", follow_up)
  host.expect_string("dispatch_ordered_batch", "world.scheduler-order")
  if follow_up then
    host.expect_string("dispatch_ordered_batch", "world.scheduler-order")
  end
  return host.run()
end

return {
  cases = cases,
  single_batch = function() return check_batches(false) end,
  follow_up_batch = function() return check_batches(true) end,
}
