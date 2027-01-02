-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("world.company-stock", 0)
  return nil
end

return {select = select}
