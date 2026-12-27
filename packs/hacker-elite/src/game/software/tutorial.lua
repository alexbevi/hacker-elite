-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(title)
  if title == "Tutorial" then return "tutorial" end
  return "legacy"
end

return {select = select}
