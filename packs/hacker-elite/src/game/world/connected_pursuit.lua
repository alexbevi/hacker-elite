-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(monitor_due)
  if monitor_due then host.update_monitor() end
  local outcome = host.advance_pursuit()
  if outcome == "caught" then return nil end
  if outcome == "begin-trace" then host.begin_trace() end
  host.update_player()
  return nil
end

return { run = run }
