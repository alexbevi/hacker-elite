-- SPDX-License-Identifier: GPL-3.0-or-later

local function accept(action, field)
  if action == "cycle-type" or action == "submit" then return action end
  if field == "none" then return "" end
  if action == "enter" then return "submit" end
  return "input"
end

return {accept = accept}
