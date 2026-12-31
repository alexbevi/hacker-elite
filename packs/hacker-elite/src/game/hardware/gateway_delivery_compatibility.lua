-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("gateway.exchange")
  return nil
end

return {select = select}
