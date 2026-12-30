-- SPDX-License-Identifier: GPL-3.0-or-later

local function select_policy(_, launch_tutorial)
  if launch_tutorial then return "hacker-elite:gateway-tutorial-map-handoff" end
  return "hacker-elite:gateway-notice-map-handoff"
end

return {select = select_policy}
