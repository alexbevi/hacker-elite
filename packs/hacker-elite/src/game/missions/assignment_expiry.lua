-- SPDX-License-Identifier: GPL-3.0-or-later

local function apply(approved, expire)
  if approved() then expire() end
end

return {apply = apply}
