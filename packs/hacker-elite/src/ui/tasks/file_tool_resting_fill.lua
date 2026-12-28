-- SPDX-License-Identifier: GPL-3.0-or-later

local function fill(capability)
  if capability == "defrag" then return 0 end
  return 100
end

return {fill = fill}
