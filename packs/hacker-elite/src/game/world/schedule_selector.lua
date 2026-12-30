-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_registration()
  host.bind("world.schedule")
  return nil
end

return {select = select_registration}
