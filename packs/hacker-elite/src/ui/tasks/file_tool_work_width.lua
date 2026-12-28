-- SPDX-License-Identifier: GPL-3.0-or-later

local function conversion(capability)
  if capability == "defrag" then return "integer" end
  return "x87"
end

return {conversion = conversion}
