-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  local outcome = host.campaign_contact()
  if outcome == "retain" then return false end
  if outcome == "ordinary" then host.settle_ordinary() end
  return true
end

return { run = run }
