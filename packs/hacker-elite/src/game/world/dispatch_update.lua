-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local dispatched = host.dispatch_due_before("world.dispatch-policy", host.dispatch_date())
  if dispatched or host.is_terminal() then
    host.apply_speed("world.post-dispatch-speed")
  end
  return nil
end

return { run = run }
