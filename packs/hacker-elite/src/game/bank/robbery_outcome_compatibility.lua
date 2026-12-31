-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("bank.robbery-outcome")
  return nil
end

return {select = select}
