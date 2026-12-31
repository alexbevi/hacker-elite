-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  host.bind("bank.loan-interest")
  return nil
end

return {select = select}
