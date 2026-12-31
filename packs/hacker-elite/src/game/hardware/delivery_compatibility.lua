-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_warning)
  host.bind("hardware.market")
  return nil
end

return {select = select}
