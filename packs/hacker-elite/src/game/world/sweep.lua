-- SPDX-License-Identifier: GPL-3.0-or-later

local function sweep()
  host.computer_activity()
  if host.has_recipient_mail() then
    host.deliver_recipient_mail()
  end
  host.dispatch_due_events()
  return nil
end

return { sweep = sweep }
