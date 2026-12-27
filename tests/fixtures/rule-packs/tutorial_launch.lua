-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(title, version)
  if title == "Pack_Tutorial" and version == 2.5 then return "tutorial" end
  if title == "Tutorial" then return "unavailable" end
  return "legacy"
end

return {select = select}
