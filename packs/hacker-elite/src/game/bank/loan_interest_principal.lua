-- SPDX-License-Identifier: GPL-3.0-or-later
local function apply(principal, interest)
  return ((principal + interest + 0x80000000) & 0xffffffff) - 0x80000000
end

return {apply = apply}
