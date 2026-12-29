-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(modal, retained, remote)
  if modal then return "" end
  if retained then return "retained" end
  if remote then return "remote" end
  return ""
end

return {handle = handle}
