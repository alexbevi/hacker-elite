-- SPDX-License-Identifier: GPL-3.0-or-later

local function order(running)
  if running then return "toolbar header notifications" end
  return "toolbar header notification-motion"
end

return {order = order}
