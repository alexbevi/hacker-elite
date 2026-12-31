-- SPDX-License-Identifier: GPL-3.0-or-later

local function advance(_, current)
  return ((current + 1 + 0x80000000) & 0xffffffff) - 0x80000000
end

return {advance = advance}
