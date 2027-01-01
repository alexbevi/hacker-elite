-- SPDX-License-Identifier: GPL-3.0-or-later

local inventory = (...).installed_software
local lookup

local function select(count, index, rounded)
  lookup = lookup or inventory.launch_lookup(count)
  return lookup(index, rounded)
end

return {select = select}
