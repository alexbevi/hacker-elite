-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(notifications, _finance, _status, current_account, financial_state, uplink, neuromancer)
  if notifications then host.prepare_notifications() end
  if current_account or financial_state then host.prepare_finance() end
  if uplink or neuromancer then host.prepare_status() end
  return "prepared"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
