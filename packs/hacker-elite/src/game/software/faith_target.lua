-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_, candidates)
  if candidates == 0 then return 0 end
  return 1
end

return {select = select}
