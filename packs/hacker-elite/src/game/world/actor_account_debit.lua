-- SPDX-License-Identifier: GPL-3.0-or-later

local sign = 0x80000000
local word = 0xffffffff

local function subtract(balance, fee)
  return ((balance - fee + sign) & word) - sign
end

return { subtract = subtract }
