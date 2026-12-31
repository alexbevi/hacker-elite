-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(count)
  return count > 0 and 1 or 0
end

return { select = select }
