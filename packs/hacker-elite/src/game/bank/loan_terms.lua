-- SPDX-License-Identifier: GPL-3.0-or-later

local function annual_rate(loan)
  if loan <= 3000 then return 20 end
  if loan <= 7000 then return 40 end
  if loan <= 10000 then return 70 end
  return 100
end

return {annual_rate = annual_rate}
