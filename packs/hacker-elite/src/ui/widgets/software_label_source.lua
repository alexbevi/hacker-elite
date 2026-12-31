-- SPDX-License-Identifier: GPL-3.0-or-later

local function select(_, market, view)
  if market then return "market" end
  if view then return "view" end
  return "file"
end

return {select = select}
