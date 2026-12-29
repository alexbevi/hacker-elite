-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_policies()
  host.bind("world.scheduler-flow", "world.scheduler-order", "world.scheduler-pass")
  return nil
end

return { select = select_policies }
