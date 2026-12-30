-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_policy()
  host.bind("world.queue-policy")
  return nil
end

return {select = select_policy}
