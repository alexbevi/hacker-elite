-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_sweep()
  host.bind("world.disconnected-sweep")
  return nil
end

return {select = select_sweep}
