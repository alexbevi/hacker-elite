-- SPDX-License-Identifier: GPL-3.0-or-later

local function run(charging, has_account)
  if charging and has_account then host.debit() end
  host.notice("Uplink Corporation", "fee")
  return nil
end

return {run = run}
