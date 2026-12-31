-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(notifications, _finance, _status, _account, _financial, _uplink, _neuromancer,
                      pane, account_changed, financial_changed, uplink_changed, neuromancer_changed)
  if notifications then host.prepare_notifications() end
  if pane == "finance" and (account_changed or financial_changed) then
    host.prepare_finance()
  elseif pane == "status" and (uplink_changed or neuromancer_changed) then
    host.prepare_status()
  end
  return "prepared"
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
