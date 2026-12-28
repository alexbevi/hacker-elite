-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local order = "world.scheduler-order"
  host.dispatch_ordered_batch(order)
  if host.should_dispatch_follow_up("world.scheduler-pass") then
    host.dispatch_ordered_batch(order)
  end
  return nil
end

return { run = run }
