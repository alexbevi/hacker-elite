-- SPDX-License-Identifier: GPL-3.0-or-later

local function accept(action, field)
  if action == "cycle-type" or action == "submit" then return true end
  return field ~= "none"
end

return {accept = accept}
