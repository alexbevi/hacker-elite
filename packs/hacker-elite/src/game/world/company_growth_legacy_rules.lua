-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("world.company-growth", "world.company-stock")
  return nil
end

return {select = select}
