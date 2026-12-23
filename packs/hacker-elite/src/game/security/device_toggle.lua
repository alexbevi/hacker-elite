-- SPDX-License-Identifier: GPL-3.0-or-later
local monitor = 4

local function decide(kind, enabled, bypassed, proxy_running, other_monitor_running)
  if proxy_running then return "denied" end

  local starting_monitor = kind == monitor and not enabled and not bypassed
  if other_monitor_running or starting_monitor then return "trace" end
  return "toggle"
end

return { decide = decide }
