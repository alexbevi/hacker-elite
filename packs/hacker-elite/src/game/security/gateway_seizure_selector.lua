-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_warning)
  host.bind("world.gateway-seizure")
  return nil
end

return {select = select}
