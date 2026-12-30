-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_update()
  host.bind("world.dispatch-update")
  return nil
end

return {select = select_update}
