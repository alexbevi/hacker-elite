-- SPDX-License-Identifier: GPL-3.0-or-later
local function select_policies()
  host.bind("world.scheduler-reservations", "world.scheduler-insertion", "world.retained-scene-insertion")
  return nil
end

return {select = select_policies}
