-- SPDX-License-Identifier: GPL-3.0-or-later

local function prepare(activity_due)
  if activity_due then host.computer_activity() end
  if host.connected() and host.has_recipient_mail() then host.deliver_recipient_mail() end
  return nil
end

return { prepare = prepare }
